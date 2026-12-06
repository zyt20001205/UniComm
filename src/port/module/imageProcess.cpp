#include "port/module/imageProcess.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <opencv2/features.hpp>
#include <opencv2/geometry/2d.hpp>
#include <opencv2/imgproc.hpp>
#include <yaml-cpp/yaml.h>

#include "types/portTypes.h"
#include "util/uniCast.h"

// public
QList<ImageProcess::ProcessResult> ImageProcess::process(const QImage &frame) {
    QList<ProcessResult> results{};
    const auto pipelineConfig = m_config["pipeline"].toArray();
    const auto recognitionConfig = m_config["recognition"].toObject();
    auto rois = m_config["rois"].toArray();
    if (rois.isEmpty()) rois.append(QJsonArray{0, 0, frame.width(), frame.height()});
    const auto rgb = frame.convertToFormat(QImage::Format_RGB888);
    const auto pixels = uni_cast<cv::Mat>(rgb);

    for (const auto &region: rois) {
        ProcessResult processResult{};
        // roi
        const cv::Mat area = roi(pixels, region.toArray());
        if (area.empty()) {
            processResult.result = {{"text", ""}, {"items", QVariantList{}}, {"width", 0}, {"height", 0}};
            results.append(processResult);
            continue;
        }
        processResult.roiFrame = area.data == pixels.data && area.size() == pixels.size() ? rgb : uni_cast<QImage>(area, rgb.format());
        // pipeline
        const cv::Mat output = pipeline(area, pipelineConfig);
        processResult.pipelineFrame = output.data == area.data ? processResult.roiFrame : uni_cast<QImage>(output, output.channels() == 1 ? QImage::Format_Grayscale8 : QImage::Format_RGB888);
        // recognition
        processResult.result = recognition(output, recognitionConfig);
        processResult.result["width"] = output.cols;
        processResult.result["height"] = output.rows;
        // append
        results.append(processResult);
    }
    return results;
}

const QStringList &ImageProcess::yoloClasses() {
    static const QStringList classes{
        "person", "bicycle", "car", "motorcycle", "airplane", "bus", "train", "truck", "boat", "traffic light",
        "fire hydrant", "stop sign", "parking meter", "bench", "bird", "cat", "dog", "horse", "sheep", "cow",
        "elephant", "bear", "zebra", "giraffe", "backpack", "umbrella", "handbag", "tie", "suitcase", "frisbee",
        "skis", "snowboard", "sports ball", "kite", "baseball bat", "baseball glove", "skateboard", "surfboard",
        "tennis racket", "bottle", "wine glass", "cup", "fork", "knife", "spoon", "bowl", "banana", "apple",
        "sandwich", "orange", "broccoli", "carrot", "hot dog", "pizza", "donut", "cake", "chair", "couch",
        "potted plant", "bed", "dining table", "toilet", "tv", "laptop", "mouse", "remote", "keyboard", "cell phone",
        "microwave", "oven", "toaster", "sink", "refrigerator", "book", "clock", "vase", "scissors",
        "teddy bear", "hair drier", "toothbrush"
    };
    return classes;
}

// private: roi
cv::Mat ImageProcess::roi(const cv::Mat &frame, const QJsonArray &region) {
    if (frame.empty()) return {};
    if (region.size() == 4)
        return rectRoi(frame, {region[0].toInt(), region[1].toInt(), region[2].toInt(), region[3].toInt()});
    if (region.size() == 8) {
        std::array<cv::Point2f, 4> corners;
        for (int i = 0; i < 4; ++i) {
            corners[i] = cv::Point2i(region[2 * i].toInt(), region[2 * i + 1].toInt());
        }
        return quadRoi(frame, corners);
    }
    return {};
}

cv::Mat ImageProcess::rectRoi(const cv::Mat &frame, const cv::Rect &rect) {
    if (rect.empty()) return {};
    const cv::Rect overlap = rect & cv::Rect(0, 0, frame.cols, frame.rows);
    if (overlap == rect) {
        const cv::Mat view = frame(rect);
        // A standalone header keeps neighbourhood filters inside the ROI without copying it.
        return cv::Mat(view.size(), view.type(), view.data, view.step);
    }
    cv::Mat padded(rect.size(), frame.type(), cv::Scalar::all(0));
    if (!overlap.empty()) frame(overlap).copyTo(padded(overlap - rect.tl()));
    return padded;
}

cv::Mat ImageProcess::quadRoi(const cv::Mat &frame, const std::array<cv::Point2f, 4> &corners) {
    if (!cv::isContourConvex(corners)) return {};
    const int w = qRound(std::max(cv::norm(corners[1] - corners[0]), cv::norm(corners[3] - corners[2])));
    const int h = qRound(std::max(cv::norm(corners[3] - corners[0]), cv::norm(corners[2] - corners[1])));
    if (w <= 0 || h <= 0) return {};
    const float right = static_cast<float>(w), bottom = static_cast<float>(h);
    const std::array<cv::Point2f, 4> dst{{{0, 0}, {right, 0}, {right, bottom}, {0, bottom}}};
    cv::Mat output;
    cv::warpPerspective(frame, output, cv::getPerspectiveTransform(corners.data(), dst.data()), {w, h});
    return output;
}

// private: pipeline
cv::Mat ImageProcess::pipeline(cv::Mat frame, const QJsonArray &steps) {
    for (const auto &value: steps) {
        const auto step = value.toObject();
        switch (static_cast<ImageOperation::Value>(step["type"].toInt())) {
            case ImageOperation::Scale: {
                const float ratio = static_cast<float>(step["ratio"].toDouble(1));
                const int interpolation = step["interpolation"].toInt();
                frame = scale(frame, ratio, interpolation);
            }
            break;
            case ImageOperation::Rotate:
                frame = rotate(frame, step["angle"].toDouble());
                break;
            case ImageOperation::Flip:
                frame = flip(frame, step["direction"].toInt(1));
                break;
            case ImageOperation::Blur:
                frame = blur(frame, step["method"].toInt(), step["kernelSize"].toInt(3));
                break;
            case ImageOperation::Threshold: {
                const int thresh = step["thresh"].toInt();
                const int maxval = step["maxval"].toInt();
                const int mode = step["mode"].toInt();
                frame = threshold(frame, thresh, maxval, mode);
            }
            break;
            case ImageOperation::ColorMask: {
                const auto hue = step["hue"].toArray();
                const auto saturation = step["saturation"].toArray();
                const auto valueRange = step["value"].toArray();
                frame = colorMask(frame, {hue.at(0).toDouble(), saturation.at(0).toDouble(), valueRange.at(0).toDouble()},
                                  {hue.at(1).toDouble(), saturation.at(1).toDouble(), valueRange.at(1).toDouble()});
            }
            break;
            case ImageOperation::Morphology:
                frame = morphology(frame, step["method"].toInt(cv::MORPH_OPEN), step["kernelSize"].toInt(3));
                break;
            default: break;
        }
    }
    return frame;
}

cv::Mat ImageProcess::scale(const cv::Mat &input, const float ratio, const int interpolation) {
    const int newWidth = static_cast<int>(input.cols * ratio);
    const int newHeight = static_cast<int>(input.rows * ratio);
    cv::Mat output{};
    cv::resize(input, output, cv::Size(newWidth, newHeight), 0, 0, interpolation);
    return output;
}

cv::Mat ImageProcess::rotate(const cv::Mat &input, const double angle) {
    if (angle == 0) return input;
    cv::Mat output{};
    if (angle == 90 || angle == -90 || std::abs(angle) == 180) {
        const auto direction = angle == 90 ? cv::ROTATE_90_COUNTERCLOCKWISE : angle == -90 ? cv::ROTATE_90_CLOCKWISE : cv::ROTATE_180;
        cv::rotate(input, output, direction);
        return output;
    }

    const cv::Point2f center((input.cols - 1) * 0.5f, (input.rows - 1) * 0.5f);
    auto matrix = cv::getRotationMatrix2D(center, angle, 1);
    const double cosine = std::abs(matrix.at<double>(0, 0));
    const double sine = std::abs(matrix.at<double>(0, 1));
    const cv::Size size(static_cast<int>(std::ceil(input.cols * cosine + input.rows * sine)),
                        static_cast<int>(std::ceil(input.cols * sine + input.rows * cosine)));
    // Center the rotated image in the expanded canvas.
    matrix.at<double>(0, 2) += (size.width - input.cols) * 0.5;
    matrix.at<double>(1, 2) += (size.height - input.rows) * 0.5;
    cv::warpAffine(input, output, matrix, size, cv::INTER_LINEAR);
    return output;
}

cv::Mat ImageProcess::flip(const cv::Mat &input, const int direction) {
    cv::Mat output{};
    cv::flip(input, output, direction);
    return output;
}

cv::Mat ImageProcess::blur(const cv::Mat &input, const int method, const int kernelSize) {
    cv::Mat output{};
    if (method == 0) cv::GaussianBlur(input, output, cv::Size(kernelSize, kernelSize), 0);
    else cv::medianBlur(input, output, kernelSize);
    return output;
}

cv::Mat ImageProcess::threshold(const cv::Mat &input, const int thresh, const int maxval, const int mode) {
    cv::Mat output{};
    if (input.channels() != 1) {
        cv::Mat gray{};
        cv::cvtColor(input, gray, cv::COLOR_RGB2GRAY);
        cv::threshold(gray, output, thresh, maxval, mode);
    } else {
        cv::threshold(input, output, thresh, maxval, mode);
    }
    return output;
}

cv::Mat ImageProcess::colorMask(const cv::Mat &input, const cv::Scalar &lower, const cv::Scalar &upper) {
    cv::Mat rgb = input;
    if (input.channels() == 1) cv::cvtColor(input, rgb, cv::COLOR_GRAY2RGB);
    cv::Mat hsv{}, mask{};
    cv::cvtColor(rgb, hsv, cv::COLOR_RGB2HSV);
    if (lower[0] <= upper[0]) {
        cv::inRange(hsv, lower, upper, mask);
    } else {
        cv::Mat lowHue;
        cv::inRange(hsv, lower, cv::Scalar(179, upper[1], upper[2]), mask);
        cv::inRange(hsv, cv::Scalar(0, lower[1], lower[2]), upper, lowHue);
        cv::bitwise_or(mask, lowHue, mask);
    }
    return mask;
}

cv::Mat ImageProcess::morphology(const cv::Mat &input, const int method, const int kernelSize) {
    const auto kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(kernelSize, kernelSize));
    cv::Mat output{};
    cv::morphologyEx(input, output, method, kernel);
    return output;
}

// private: recognition
QVariantHash ImageProcess::recognition(const cv::Mat &frame, const QJsonObject &recognition) {
    const auto asGray = [](const cv::Mat &image) {
        if (image.channels() == 1) return image;
        cv::Mat gray;
        cv::cvtColor(image, gray, cv::COLOR_RGB2GRAY);
        return gray;
    };
    QPoint point(-1, -1);
    switch (static_cast<RecognitionMethod::Value>(recognition["mode"].toInt())) {
        case RecognitionMethod::OCR:
            return ocr(frame);
        case RecognitionMethod::YOLO: {
            cv::Mat rgb = frame;
            if (frame.channels() == 1) cv::cvtColor(frame, rgb, cv::COLOR_GRAY2RGB);
            return yolo(rgb, recognition["minConfidence"].toInt(35), recognition["classes"].toArray());
        }
        case RecognitionMethod::TemplateMatch: {
            const auto templateUrl = recognition["template"].toString();
            if (m_templateUrl != templateUrl) {
                m_templateUrl = templateUrl;
                const QImage image = QImage(m_templateUrl.toLocalFile()).convertToFormat(QImage::Format_RGB888);
                m_template.release();
                if (!image.isNull()) {
                    m_template = asGray(uni_cast<cv::Mat>(image));
                }
            }
            if (!m_template.empty()) point = templateMatch(asGray(frame), m_template);
            break;
        }
        case RecognitionMethod::Corner: {
            const auto gray = asGray(frame);
            switch (static_cast<CornerAlgorithm::Value>(recognition["algorithm"].toInt(CornerAlgorithm::ShiTomasi))) {
                case CornerAlgorithm::ShiTomasi: point = goodFeaturesToTrack(gray);
                    break;
                case CornerAlgorithm::Harris: point = cornerHarris(gray);
                    break;
                default: break;
            }
            break;
        }
        default: break;
    }
    if (point == QPoint(-1, -1)) return {{"text", ""}, {"items", QVariantList{}}};
    return {
        {"text", QString("%1,%2").arg(point.x()).arg(point.y())},
        {"items", QVariantList{QVariantHash{{"x", point.x()}, {"y", point.y()}, {"width", 0}, {"height", 0}}}}
    };
}

QVariantHash ImageProcess::ocr(const cv::Mat &frame) {
    try {
        if (m_ocrNet.empty()) {
            const auto path = QCoreApplication::applicationDirPath() + "/paddleocr/rec/";
            QFile config(path + "inference.yml"), model(path + "inference.onnx");
            for (QFile *file: {&config, &model}) {
                if (!file->open(QIODevice::ReadOnly))
                    return {{"text", file->fileName() + ": " + file->errorString()}, {"items", QVariantList{}}};
            }
            const auto dictionary = YAML::Load(config.readAll().toStdString())["PostProcess"]["character_dict"];
            if (!dictionary.IsSequence() || !dictionary.size())
                return {{"text", "OCR character dictionary missing"}, {"items", QVariantList{}}};
            QStringList characters{QString{}}; // CTC blank at index 0; Paddle appends space after the dictionary.
            characters.reserve(dictionary.size() + 2);
            for (const auto &entry: dictionary) characters.append(QString::fromStdString(entry.as<std::string>()));
            characters.append(QStringLiteral(" "));
            const auto bytes = model.readAll();
            m_ocrNet = cv::dnn::readNetFromONNX(bytes.constData(), bytes.size(), cv::dnn::ENGINE_NEW);
            m_ocrCharacters = std::move(characters);
        }

        constexpr int height = 48;
        const int width = std::clamp(cvCeil(static_cast<double>(frame.cols) * height / frame.rows), 1, 3200);
        cv::Mat resized, bgr;
        cv::resize(frame, resized, {width, height});
        cv::cvtColor(resized, bgr, frame.channels() == 1 ? cv::COLOR_GRAY2BGR : cv::COLOR_RGB2BGR);
        cv::Mat input(height, std::max(320, width), CV_32FC3, cv::Scalar::all(0));
        bgr.convertTo(input.colRange(0, width), CV_32F, 1.0 / 127.5, -1.0);
        m_ocrNet.setInput(cv::dnn::blobFromImage(input));
        const cv::Mat scores = m_ocrNet.forward();
        CV_Assert(scores.type() == CV_32F && scores.dims == 3 && scores.size[0] == 1 && scores.size[2] == m_ocrCharacters.size());

        QString text;
        double confidence = 0;
        int count = 0, previous = 0;
        for (int step = 0; step < scores.size[1]; ++step) {
            const auto *row = scores.ptr<float>(0, step);
            const auto *best = std::max_element(row, row + scores.size[2]);
            const int index = static_cast<int>(best - row);
            if (index != 0 && index != previous) {
                text += m_ocrCharacters.at(index);
                confidence += *best;
                ++count;
            }
            previous = index;
        }
        QVariantList items;
        if (count) items.append(QVariantHash{{"x", 0}, {"y", 0}, {"width", frame.cols}, {"height", frame.rows},
                                             {"text", text}, {"confidence", confidence * 100 / count}});
        return {{"text", text}, {"items", items}};
    } catch (const std::exception &error) {
        return {{"text", QString::fromUtf8(error.what())}, {"items", QVariantList{}}};
    }
}

QVariantHash ImageProcess::yolo(const cv::Mat &rgb, const int minConfidence, const QJsonArray &selectedClasses) {
    const auto &classes = yoloClasses();
    try {
        if (m_yoloNet.empty()) {
            QFile file(QCoreApplication::applicationDirPath() + "/yolo/yolo26s.onnx");
            if (!file.open(QIODevice::ReadOnly)) {
                return {{"text", file.fileName() + ": " + file.errorString()}, {"items", QVariantList{}}};
            }
            const auto model = file.readAll();
            m_yoloNet = cv::dnn::readNetFromONNX(model.constData(), model.size(), cv::dnn::ENGINE_NEW);
        }

        constexpr int side = 640;
        const double scale = static_cast<double>(side) / std::max(rgb.cols, rgb.rows);
        const cv::Size size(std::max(1, qRound(rgb.cols * scale)), std::max(1, qRound(rgb.rows * scale)));
        const cv::Rect content((side - size.width) / 2, (side - size.height) / 2, size.width, size.height);
        cv::Mat padded(side, side, CV_8UC3, cv::Scalar::all(114));
        cv::resize(rgb, padded(content), size);
        m_yoloNet.setInput(cv::dnn::blobFromImage(padded, 1.0 / 255));
        const cv::Mat detections = m_yoloNet.forward();
        CV_Assert(detections.dims == 3 && detections.size[0] == 1 && detections.size[2] == 6 && detections.type() == CV_32F);

        QVariantList items;
        QStringList labels;
        // Rows contain x1, y1, x2, y2 in letterboxed pixels, confidence, and class ID.
        const auto x = [&](float u) { return std::clamp(qRound((u - content.x) * rgb.cols / size.width), 0, rgb.cols); };
        const auto y = [&](float v) { return std::clamp(qRound((v - content.y) * rgb.rows / size.height), 0, rgb.rows); };
        for (int row = 0; row < detections.size[1]; ++row) {
            const float *box = detections.ptr<float>(0, row);
            const float confidence = box[4];
            if (confidence * 100 < minConfidence) continue;
            const int classId = static_cast<int>(box[5]);
            if (classId < 0 || classId >= classes.size()) continue;
            const auto &label = classes.at(classId);
            if (!selectedClasses.isEmpty() && !selectedClasses.contains(label)) continue;

            const int left = x(box[0]), right = x(box[2]);
            const int top = y(box[1]), bottom = y(box[3]);
            if (right <= left || bottom <= top) continue;
            labels.append(label);
            items.append(QVariantHash{
                {"x", left}, {"y", top}, {"width", right - left}, {"height", bottom - top},
                {"text", label}, {"confidence", confidence * 100}
            });
        }
        return {{"text", labels.join(", ")}, {"items", items}};
    } catch (const cv::Exception &error) {
        return {{"text", QString::fromUtf8(error.what())}, {"items", QVariantList{}}};
    }
}

QPoint ImageProcess::templateMatch(const cv::Mat &gray, const cv::Mat &pattern) {
    if (pattern.cols > gray.cols || pattern.rows > gray.rows) return {-1, -1};

    cv::Mat response{};
    cv::matchTemplate(gray, pattern, response, cv::TM_CCOEFF_NORMED);

    double maxValue = 0;
    cv::Point maxLocation{};
    cv::minMaxLoc(response, nullptr, &maxValue, nullptr, &maxLocation);
    if (maxValue <= 0.8) return {-1, -1};
    return {maxLocation.x + pattern.cols / 2, maxLocation.y + pattern.rows / 2};
}

QPoint ImageProcess::goodFeaturesToTrack(const cv::Mat &gray) {
    std::vector<cv::Point2f> corners{};
    cv::goodFeaturesToTrack(gray, corners, 1, 0.01, 10);
    if (corners.empty()) return {-1, -1};
    return {qRound(corners.front().x), qRound(corners.front().y)};
}

QPoint ImageProcess::cornerHarris(const cv::Mat &gray) {
    cv::Mat response{};
    cv::cornerHarris(gray, response, 2, 3, 0.04);
    double maxValue = 0;
    cv::Point maxLocation{};
    cv::minMaxLoc(response, nullptr, &maxValue, nullptr, &maxLocation);
    if (maxValue <= 0) return {-1, -1};
    return {maxLocation.x, maxLocation.y};
}
