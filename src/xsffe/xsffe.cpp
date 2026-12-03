
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/photo.hpp>
#include <opencv2/geometry/2d.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

using namespace cv;
using namespace std;

static double medianValue(vector<int> values)
{
    if (values.empty()) return 0;

    sort(values.begin(), values.end());
    int n = (int)values.size();

    if (n % 2 == 1)
        return values[n / 2];

    return (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

static bool xsffe(
    const Mat& input,
    const Mat& mask,
    const Mat& orientationImage,
    Mat& result)
{
    if (input.empty() || mask.empty() || orientationImage.empty())
        return false;

    if (input.size() != mask.size() ||
        input.size() != orientationImage.size())
        return false;

    // XSFFE default parameters
    const int windowHeight = 23;
    const int windowWidth = 43;
    const int step = 16;
    const int border = 15;
    const int minValidDistances = 4;
    const int periodMin = 5;
    const int periodMax = 20;
    const int medianSize = 5;
    const int blurSize = 3;
    const int finalBlurSize = 33;
    const int diffusionSize = 21;

    Mat image = input.clone();
    Mat binaryMask;

    threshold(mask, binaryMask, 0, 255, THRESH_BINARY);

    medianBlur(image, image, medianSize);
    GaussianBlur(image, image, Size(blurSize, blurSize), 0);

    // Convert 8-bit GBFOE visualization back to radians.
    Mat orientationField;
    orientationImage.convertTo(
        orientationField,
        CV_32F,
        CV_PI / 255.0
    );

    Mat angles = 180.0 - orientationField * (180.0 / CV_PI);

    // Distance from fingerprint boundary.
    Mat paddedMask, maskDistance;

    copyMakeBorder(
        binaryMask,
        paddedMask,
        1, 1, 1, 1,
        BORDER_CONSTANT,
        Scalar(0)
    );

    cv::distanceTransform(paddedMask, maskDistance, cv::DIST_C, 3);

    int h = image.rows;
    int w = image.cols;

    int nw = ((w - border) / step) + 1;
    int nh = ((h - border) / step) + 1;

    Mat sampled = Mat::zeros(nh, nw, CV_32F);

    int wndHW = windowWidth / 2;
    int wndHH = windowHeight / 2;

    for (int iy = 0, y = border;
         y < h - border;
         y += step, iy++)
    {
        for (int ix = 0, x = border;
             x < w - border;
             x += step, ix++)
        {
            if (iy >= nh || ix >= nw)
                continue;

            // Ignore points close to the fingerprint boundary.
            if (maskDistance.at<float>(y + 1, x + 1) < border)
                continue;

            double angle = angles.at<float>(y, x);

           cv::Mat transform = cv::getRotationMatrix2D(
                Point2f((float)x, (float)y),
                angle,
                1.0
            );

            transform.at<double>(0, 2) += wndHW - x;
            transform.at<double>(1, 2) += wndHH - y;

            Mat region;

            warpAffine(
                image,
                region,
                transform,
                Size(windowWidth, windowHeight),
                INTER_LINEAR,
                BORDER_REFLECT
            );

            // X-signature: sum of each row.
            vector<int> xs(windowHeight, 0);

            for (int r = 0; r < windowHeight; r++)
            {
                for (int c = 0; c < windowWidth; c++)
                    xs[r] += region.at<uchar>(r, c);
            }

            vector<int> maxima;
            vector<int> minima;

            for (int i = 1; i < windowHeight - 1; i++)
            {
                if (xs[i] > xs[i - 1] && xs[i] >= xs[i + 1])
                    maxima.push_back(i);

                if (xs[i] < xs[i - 1] && xs[i] <= xs[i + 1])
                    minima.push_back(i);
            }

            if ((int)(maxima.size() + minima.size()) <
                2 + minValidDistances)
                continue;

            vector<int> validDistances;

            for (size_t i = 1; i < maxima.size(); i++)
            {
                int distance = maxima[i] - maxima[i - 1];

                if (distance >= periodMin && distance <= periodMax)
                    validDistances.push_back(distance);
            }

            for (size_t i = 1; i < minima.size(); i++)
            {
                int distance = minima[i] - minima[i - 1];

                if (distance >= periodMin && distance <= periodMax)
                    validDistances.push_back(distance);
            }

            if ((int)validDistances.size() < minValidDistances)
                continue;

            double mv = medianValue(validDistances);

            vector<int> closeDistances;

            for (int distance : validDistances)
            {
                if (abs(distance - mv) <= 2)
                    closeDistances.push_back(distance);
            }

            if (!closeDistances.empty())
            {
                double sum = 0;

                for (int distance : closeDistances)
                    sum += distance;

                sampled.at<float>(iy, ix) =
                    (float)(sum / closeDistances.size());
            }
        }
    }

    // Expand the low-resolution map.
    int b1 = border - 1 - step / 2;
    int lowResB1 = (b1 + step - 1) / step + 1;

    Mat paddedResult;

    copyMakeBorder(
        sampled,
        paddedResult,
        lowResB1, lowResB1,
        lowResB1, lowResB1,
        BORDER_CONSTANT,
        Scalar(0)
    );

    // Fill missing frequency values.
    Mat inpaintMask;
    compare(paddedResult, 0, inpaintMask, CMP_EQ);

    if (countNonZero(inpaintMask) > 0)
    {
        inpaint(
            paddedResult,
            inpaintMask,
            paddedResult,
            (double)diffusionSize / step,
            cv::INPAINT_NS
        );
    }

    int resizedWidth = step * (nw + lowResB1 * 2);
    int resizedHeight = step * (nh + lowResB1 * 2);

    Mat resized;

    resize(
        paddedResult,
        resized,
        Size(resizedWidth, resizedHeight),
        0, 0,
        INTER_LINEAR
    );

    int offset = step * lowResB1 - b1;

    if (offset < 0 ||
        offset + h > resized.rows ||
        offset + w > resized.cols)
        return false;

    result = resized(
        Rect(offset, offset, w, h)
    ).clone();

    GaussianBlur(
        result,
        result,
        Size(finalBlurSize, finalBlurSize),
        0
    );

    result.setTo(0, binaryMask == 0);

    return true;
}

int main(int argc, char* argv[])
{
    if (argc != 5)
    {
        cerr << "Kullanim: xsffe input.bmp mask.png orientation.png frequency.png\n";
        return 1;
    }

    Mat input = imread(argv[1], IMREAD_GRAYSCALE);
    Mat mask = imread(argv[2], IMREAD_GRAYSCALE);
    Mat orientation = imread(argv[3], IMREAD_GRAYSCALE);

    if (input.empty() || mask.empty() || orientation.empty())
    {
        cerr << "Giris dosyalari okunamadi.\n";
        return 1;
    }

    Mat frequency;

    if (!xsffe(input, mask, orientation, frequency))
    {
        cerr << "XSFFE islemi basarisiz.\n";
        return 1;
    }

    if (!imwrite(argv[4], frequency))
    {
        cerr << "Frekans haritasi kaydedilemedi.\n";
        return 1;
    }

    cout << "XSFFE islemi tamamlandi.\n";
    cout << "Frekans haritasi: " << argv[4] << "\n";

    return 0;
}
