#ifndef UNICOMM_IMAGEPROCESS_H
#define UNICOMM_IMAGEPROCESS_H

#include <array>
#include <optional>
#include <utility>
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QUrl>
#include <QVariantHash>
#include <opencv2/core/mat.hpp>
#include <opencv2/dnn.hpp>

class ImageProcess final {
public:
    struct ProcessResult {
        QImage roiFrame;
        QImage pipelineFrame;
        QVariantHash result;
    };

    void configSet(const QJsonObject &config) {
        m_config = config;
    }

    [[nodiscard]] QList<ProcessResult> process(const QImage &frame);

    [[nodiscard]] static const QStringList &yoloClasses();

private:
    [[nodiscard]] static cv::Mat roi(const cv::Mat &frame, const QJsonArray &region);

    [[nodiscard]] static cv::Mat rectRoi(const cv::Mat &frame, const cv::Rect &rect);

    [[nodiscard]] static cv::Mat quadRoi(const cv::Mat &frame, const std::array<cv::Point2f, 4> &corners);

    [[nodiscard]] static cv::Mat pipeline(cv::Mat frame, const QJsonArray &steps);

    [[nodiscard]] static cv::Mat scale(const cv::Mat &input, float ratio, int interpolation);

    [[nodiscard]] static cv::Mat rotate(const cv::Mat &input, double angle);

    [[nodiscard]] static cv::Mat flip(const cv::Mat &input, int direction);

    [[nodiscard]] static cv::Mat blur(const cv::Mat &input, int method, int kernelSize);

    [[nodiscard]] static cv::Mat threshold(const cv::Mat &input, int thresh, int maxval, int mode);

    [[nodiscard]] static cv::Mat colorMask(const cv::Mat &input, const cv::Scalar &lower, const cv::Scalar &upper);

    [[nodiscard]] static cv::Mat morphology(const cv::Mat &input, int method, int kernelSize);

    [[nodiscard]] QVariantHash recognition(const cv::Mat &frame, const QJsonObject &recognition);

    [[nodiscard]] QVariantHash ocr(const cv::Mat &frame, bool detection);

    [[nodiscard]] std::pair<QString, double> ocrLine(const cv::Mat &frame);

    [[nodiscard]] QVariantHash yolo(const cv::Mat &rgb, int minConfidence, const QJsonArray &classes);

    [[nodiscard]] static QPoint templateMatch(const cv::Mat &gray, const cv::Mat &pattern);

    [[nodiscard]] static QPoint goodFeaturesToTrack(const cv::Mat &gray);

    [[nodiscard]] static QPoint cornerHarris(const cv::Mat &gray);

    QJsonObject m_config{};
    QUrl m_templateUrl{};
    cv::Mat m_template{};
    cv::dnn::Net m_ocrNet{};
    struct OcrDetector {
        cv::dnn::Model model;
        float threshold, boxThreshold, unclipRatio;
        int maxCandidates;
    };
    std::optional<OcrDetector> m_ocrDetector{};
    QStringList m_ocrCharacters{};
    cv::dnn::Net m_yoloNet{};
};

#endif //UNICOMM_IMAGEPROCESS_H
