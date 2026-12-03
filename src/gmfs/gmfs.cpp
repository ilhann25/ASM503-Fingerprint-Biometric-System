
#include <opencv2/opencv.hpp>
#include <iostream>
#include <cmath>
#include <algorithm>

using namespace cv;
using namespace std;

Mat gmfs(const Mat& input)
{
    const double sigma = 13.0 / 3.0;
    const double percentile = 95.0;
    const double threshold_factor = 0.2;
    const int closing_count = 6;
    const int opening_count = 12;

    Mat image;

    if (input.empty() || input.type() != CV_8UC1) {
        cerr << "Gecersiz giris goruntusu." << endl;
        return Mat();
    }

    image = input.clone();

    // Gradient magnitude
    Mat gx, gy, magnitude;
    spatialGradient(image, gx, gy);

    Mat gx_float, gy_float;
    gx.convertTo(gx_float, CV_32F);
    gy.convertTo(gy_float, CV_32F);

    cv::magnitude(gx_float, gy_float, magnitude);

    // Gaussian smoothing
    int kernel_size = static_cast<int>(ceil(3.0 * sigma)) * 2 + 1;
    Mat average_magnitude;

    GaussianBlur(
        magnitude,
        average_magnitude,
        Size(kernel_size, kernel_size),
        sigma
    );

    // Calculate percentile threshold
    vector<float> values;
    values.reserve(magnitude.total());

    for (int y = 0; y < magnitude.rows; y++) {
        for (int x = 0; x < magnitude.cols; x++) {
            values.push_back(magnitude.at<float>(y, x));
        }
    }

    size_t percentile_index =
        static_cast<size_t>(percentile / 100.0 * (values.size() - 1));

    nth_element(
        values.begin(),
        values.begin() + percentile_index,
        values.end()
    );

    double norm_threshold = values[percentile_index] * threshold_factor;

    // Thresholding
    Mat mask;
   cv::threshold(average_magnitude, mask, norm_threshold, 255, THRESH_BINARY);
    mask.convertTo(mask, CV_8U);

    Mat kernel = getStructuringElement(
        MORPH_ELLIPSE,
        Size(3, 3)
    );

    // Morphological closing
    morphologyEx(
        mask,
        mask,
        MORPH_CLOSE,
        kernel,
        Point(-1, -1),
        closing_count
    );

    // Keep the largest connected component
    auto keepLargest = [](Mat& binary_mask) {
        Mat labels, stats, centroids;

        int count = connectedComponentsWithStats(
            binary_mask,
            labels,
            stats,
            centroids
        );

        if (count <= 1)
            return;

        int largest = 1;

        for (int i = 2; i < count; i++) {
            if (stats.at<int>(i, CC_STAT_AREA) >
                stats.at<int>(largest, CC_STAT_AREA)) {
                largest = i;
            }
        }

        binary_mask.setTo(0, labels != largest);
    };

    keepLargest(mask);

    // Fill holes not connected to image borders
    Mat inverted, labels, stats, centroids;
    bitwise_not(mask, inverted);

    int count = connectedComponentsWithStats(
        inverted,
        labels,
        stats,
        centroids
    );

    for (int i = 1; i < count; i++) {
        int left = stats.at<int>(i, CC_STAT_LEFT);
        int top = stats.at<int>(i, CC_STAT_TOP);
        int width = stats.at<int>(i, CC_STAT_WIDTH);
        int height = stats.at<int>(i, CC_STAT_HEIGHT);

        if (left > 0 && left + width < mask.cols - 1 &&
            top > 0 && top + height < mask.rows - 1) {
            mask.setTo(255, labels == i);
        }
    }

    // Morphological opening
    morphologyEx(
        mask,
        mask,
        MORPH_OPEN,
        kernel,
        Point(-1, -1),
        opening_count,
        BORDER_CONSTANT,
        Scalar(0)
    );

    // Keep only the largest component again
    keepLargest(mask);

    return mask;
}

int main(int argc, char* argv[])
{
    if (argc != 3) {
        cerr << "Kullanim: gmfs <giris.bmp> <cikis.png>" << endl;
        return 1;
    }

    Mat image = imread(argv[1], IMREAD_GRAYSCALE);

    if (image.empty()) {
        cerr << "Giris goruntusu okunamadi." << endl;
        return 1;
    }

    Mat mask = gmfs(image);

    if (mask.empty()) {
        return 1;
    }

    if (!imwrite(argv[2], mask)) {
        cerr << "Cikis goruntusu kaydedilemedi." << endl;
        return 1;
    }

    cout << "GMFS islemi tamamlandi." << endl;
    return 0;
}
