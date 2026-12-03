
#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

using namespace cv;
using namespace std;

static double percentile(vector<uchar>& values, double p)
{
    if (values.empty()) return 0.0;

    sort(values.begin(), values.end());

    double pos = (p / 100.0) * (values.size() - 1);
    int lower = (int)floor(pos);
    int upper = (int)ceil(pos);

    double fraction = pos - lower;

    return values[lower] * (1.0 - fraction)
         + values[upper] * fraction;
}

static void computeNStrengths(
    double sigma,
    const Mat& gx2,
    const Mat& gy2,
    const Mat& g2xy,
    const Mat& mask,
    Mat& strengths,
    Mat& n,
    Mat& d)
{
    sigma = max(sigma, 0.01);

    int w = (int)ceil(3.0 * sigma) * 2 + 1;
    Size kernel(w, w);

    Mat sumGx2, sumGy2, sumGx2Gy2;

    GaussianBlur(gx2, sumGx2, kernel, 0);
    GaussianBlur(gy2, sumGy2, kernel, 0);

    add(sumGx2, sumGy2, sumGx2Gy2);
    subtract(sumGx2, sumGy2, n);

    GaussianBlur(g2xy, d, kernel, sigma);

    Mat numerator, denominator;

    Mat nSquared, dSquared;

    multiply(n, n, nSquared);
    multiply(d, d, dSquared);

    add(nSquared, dSquared, numerator);
    sqrt(numerator, numerator);

    divide(numerator, sumGx2Gy2, strengths);

    strengths.setTo(0, mask == 0);
}

static bool gbfoe(
    const Mat& input,
    const Mat& mask,
    Mat& orientations,
    Mat& strengths)
{
    if (input.empty() || mask.empty())
        return false;

    if (input.size() != mask.size())
        return false;

    Mat image = input.clone();

    // Default pyfing parameters
    const double sigmaBase = 27.0;
    const double sigmaMultiplier = 43.0;
    const double sigmaSmooth = 1.25;
    const int medianSize = 5;
    const double percentileValue = 19.0;

    // Contrast stretching
    vector<uchar> pixels;

    for (int y = 0; y < image.rows; y++)
    {
        for (int x = 0; x < image.cols; x++)
        {
            if (mask.at<uchar>(y, x) != 0)
                pixels.push_back(image.at<uchar>(y, x));
        }
    }

    if (pixels.empty())
        return false;

    double v1 = percentile(pixels, percentileValue);
    double v2 = percentile(pixels, 100.0 - percentileValue);

    if (v2 > v1)
    {
        for (int y = 0; y < image.rows; y++)
        {
            for (int x = 0; x < image.cols; x++)
            {
                double value = image.at<uchar>(y, x);

                value = (value - v1) * 255.0 / (v2 - v1);
                value = max(0.0, min(255.0, value));

                image.at<uchar>(y, x) = (uchar)value;
            }
        }
    }

    // Gaussian smoothing
    int smoothW = (int)ceil(3.0 * sigmaSmooth) * 2 + 1;

    GaussianBlur(
        image,
        image,
        Size(smoothW, smoothW),
        sigmaSmooth
    );

    // Median filtering
    medianBlur(image, image, medianSize);

    // Sobel gradients
    Mat gx, gy;

    Sobel(image, gx, CV_32F, 1, 0);
    Sobel(image, gy, CV_32F, 0, 1);

    gx.setTo(0, mask == 0);
    gy.setTo(0, mask == 0);

    // Gradient components
    Mat gx2, gy2, g2xy;

    multiply(gx, gx, gx2);
    multiply(gy, gy, gy2);
    multiply(gx, gy, g2xy, -2.0);

    // First strength estimation
    Mat initialStrengths, n, d;

    computeNStrengths(
        sigmaBase,
        gx2,
        gy2,
        g2xy,
        mask,
        initialStrengths,
        n,
        d
    );

    // Calculate average strength inside mask
    Scalar average = mean(initialStrengths, mask);
    double avgStrength = average[0];

    double sigma = sigmaMultiplier * (1.0 - avgStrength);

    // Final orientation and strength estimation
    computeNStrengths(
        sigma,
        gx2,
        gy2,
        g2xy,
        mask,
        strengths,
        n,
        d
    );

    // Orientation calculation
    Mat phase;

    cv::phase(n, d, phase, false);

    orientations = (phase + (float)CV_PI) * 0.5f;

    orientations = orientations - floor(CV_PI / CV_PI) * 0.0f;

    for (int y = 0; y < orientations.rows; y++)
    {
        for (int x = 0; x < orientations.cols; x++)
        {
            float& angle = orientations.at<float>(y, x);

            angle = fmod(angle, (float)CV_PI);

            if (mask.at<uchar>(y, x) == 0)
                angle = 0;
        }
    }

    return true;
}

int main(int argc, char* argv[])
{
    if (argc != 5)
    {
        cerr << "Kullanim: gmfs input.bmp mask.png orientation.png strength.png\n";
        return 1;
    }

    Mat input = imread(argv[1], IMREAD_GRAYSCALE);
    Mat mask = imread(argv[2], IMREAD_GRAYSCALE);

    if (input.empty() || mask.empty())
    {
        cerr << "Goruntu veya maske okunamadi.\n";
        return 1;
    }

    if (input.size() != mask.size())
    {
        cerr << "Goruntu ve maske boyutlari ayni olmali.\n";
        return 1;
    }

    Mat orientations, strengths;

    if (!gbfoe(input, mask, orientations, strengths))
    {
        cerr << "GBFOE islemi basarisiz.\n";
        return 1;
    }

    // Convert orientations to 8-bit visualization
    Mat orientationImage;

    orientations.convertTo(
        orientationImage,
        CV_8U,
        255.0 / CV_PI
    );

    // Convert strengths to 8-bit visualization
    Mat strengthImage;

    strengths.convertTo(
        strengthImage,
        CV_8U,
        255.0
    );

    orientationImage.setTo(0, mask == 0);
    strengthImage.setTo(0, mask == 0);

    if (!imwrite(argv[3], orientationImage) ||
        !imwrite(argv[4], strengthImage))
    {
        cerr << "Cikti dosyalari yazilamadi.\n";
        return 1;
    }

    cout << "GBFOE islemi tamamlandi.\n";
    cout << "Yonelim haritasi: " << argv[3] << "\n";
    cout << "Guc haritasi: " << argv[4] << "\n";

    return 0;
}
