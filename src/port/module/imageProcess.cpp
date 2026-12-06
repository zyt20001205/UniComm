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
    const int w = qRound(qMax(cv::norm(corners[1] - corners[0]), cv::norm(corners[3] - corners[2])));
    const int h = qRound(qMax(cv::norm(corners[3] - corners[0]), cv::norm(corners[2] - corners[1])));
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
    const auto asRgb = [](const cv::Mat &image) {
        if (image.channels() == 3) return image;
        cv::Mat rgb;
        cv::cvtColor(image, rgb, cv::COLOR_GRAY2RGB);
        return rgb;
    };
    QPoint point(-1, -1);
    switch (static_cast<RecognitionMethod::Value>(recognition["mode"].toInt())) {
        case RecognitionMethod::OCR:
            return ocr(asRgb(frame), recognition["detection"].toBool());
        case RecognitionMethod::YOLO:
            return yolo(asRgb(frame), recognition["minConfidence"].toInt(35), recognition["classes"].toArray());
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

QVariantHash ImageProcess::ocr(const cv::Mat &frame, const bool detection) {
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

        QVariantList items;
        QStringList lines;
        const auto appendLine = [&](const cv::Mat &image, const cv::Rect &box) {
            const auto [text, confidence] = ocrLine(image);
            if (text.isEmpty()) return;
            lines.append(text);
            items.append(QVariantHash{{"x", box.x}, {"y", box.y}, {"width", box.width}, {"height", box.height},
                                      {"text", text}, {"confidence", confidence}});
        };
        const cv::Rect bounds(0, 0, frame.cols, frame.rows);
        if (!detection) {
            appendLine(frame, bounds);
        } else {
            if (!m_ocrDetector) {
                const auto path = QCoreApplication::applicationDirPath() + "/paddleocr/det/";
                QFile config(path + "inference.yml"), model(path + "inference.onnx");
                for (QFile *file: {&config, &model}) {
                    if (!file->open(QIODevice::ReadOnly))
                        return {{"text", file->fileName() + ": " + file->errorString()}, {"items", QVariantList{}}};
                }
                const auto settings = YAML::Load(config.readAll().toStdString());
                const auto post = settings["PostProcess"];
                YAML::Node normalize, decode;
                for (const auto &op: settings["PreProcess"]["transform_ops"]) {
                    if (op["NormalizeImage"]) normalize = op["NormalizeImage"];
                    if (op["DecodeImage"]) decode = op["DecodeImage"];
                }
                const auto order = decode["img_mode"].as<std::string>();
                const auto fraction = QString::fromStdString(normalize["scale"].as<std::string>()).split('/');
                const double scale = fraction.first().toDouble() / fraction.value(1, "1").toDouble();
                cv::Scalar mean, gain;
                for (int i = 0; i < 3; ++i) {
                    mean[i] = normalize["mean"][i].as<double>() / scale;
                    gain[i] = scale / normalize["std"][i].as<double>();
                }
                const auto bytes = model.readAll();
                cv::dnn::Model network(cv::dnn::readNetFromONNX(bytes.constData(), bytes.size(), cv::dnn::ENGINE_NEW));
                network.setInputMean(mean).setInputScale(gain).setInputSwapRB(order == "BGR");
                m_ocrDetector.emplace(std::move(network), post["thresh"].as<float>(), post["box_thresh"].as<float>(),
                                      post["unclip_ratio"].as<float>(), post["max_candidates"].as<int>());
            }

            const double scale = qMin(1.0, 960.0 / qMax(frame.cols, frame.rows));
            const auto aligned = [scale](int size) { return 32 * qMax(1, qRound(size * scale / 32)); };
            auto &detector = *m_ocrDetector;
            detector.model.setInputSize({aligned(frame.cols), aligned(frame.rows)});
            std::vector<cv::Mat> outputs;
            detector.model.predict(frame, outputs);
            const auto &out = outputs.at(0);
            CV_Assert(out.dims == 4 && out.size[0] == 1 && out.size[1] == 1 && out.type() == CV_32F);
            const auto scores = out.reshape(1, out.size[2]);
            std::vector<std::vector<cv::Point>> contours;
            cv::findContours(scores > detector.threshold, contours, cv::RETR_LIST, cv::CHAIN_APPROX_SIMPLE);
            std::vector<std::array<cv::Point2f, 4>> boxes;
            for (int i = 0; i < detector.maxCandidates && i < static_cast<int>(contours.size()); ++i) {
                const auto &contour = contours[i];
                auto box = cv::minAreaRect(contour);
                if (qMin(box.size.width, box.size.height) < 3) continue;
                const auto region = cv::boundingRect(contour);
                cv::Mat mask = cv::Mat::zeros(region.size(), CV_8U);
                cv::drawContours(mask, contours, i, cv::Scalar(255), cv::FILLED, cv::LINE_8, cv::noArray(), 0, -region.tl());
                if (cv::mean(scores(region), mask)[0] < detector.boxThreshold) continue;
                const float expand = box.size.area() * detector.unclipRatio / (box.size.width + box.size.height);
                box.size.width += expand;
                box.size.height += expand;
                std::array<cv::Point2f, 4> corners;
                box.points(corners.data());
                std::ranges::sort(corners, {}, &cv::Point2f::x);
                if (corners[0].y > corners[1].y) std::swap(corners[0], corners[1]);
                if (corners[2].y > corners[3].y) std::swap(corners[2], corners[3]);
                for (auto &pt: corners) {
                    pt.x *= static_cast<float>(frame.cols) / scores.cols;
                    pt.y *= static_cast<float>(frame.rows) / scores.rows;
                }
                boxes.push_back({corners[0], corners[2], corners[3], corners[1]}); // TL, TR, BR, BL
            }

            // Sort by top edge, then left to right within each horizontal row.
            const auto boundsOf = [](const auto &box) { return cv::boundingRect(box); };
            std::ranges::stable_sort(boxes, {}, [&](const auto &box) { return boundsOf(box).y; });
            for (auto first = boxes.begin(); first != boxes.end();) {
                const cv::Rect row = boundsOf(*first);
                const auto end = std::find_if(std::next(first), boxes.end(), [&](const auto &box) {
                    return boundsOf(box).y > row.y + row.height / 2;
                });
                std::stable_sort(first, end, [&](const auto &a, const auto &b) { return boundsOf(a).x < boundsOf(b).x; });
                for (auto it = first; it != end; ++it) {
                    const auto &box = *it;
                    const auto line = quadRoi(frame, box);
                    if (!line.empty()) appendLine(line, boundsOf(box) & bounds);
                }
                first = end;
            }
        }
        return {{"text", lines.join('\n')}, {"items", items}};
    } catch (const std::exception &error) {
        return {{"text", QString::fromUtf8(error.what())}, {"items", QVariantList{}}};
    }
}

std::pair<QString, double> ImageProcess::ocrLine(const cv::Mat &frame) {
    constexpr int height = 48;
    const int width = qBound(1, cvCeil(static_cast<double>(frame.cols) * height / frame.rows), 3200);
    cv::Mat resized;
    cv::resize(frame, resized, {width, height});
    cv::Mat input(height, qMax(320, width), CV_32FC3, cv::Scalar::all(0));
    resized.convertTo(input.colRange(0, width), CV_32F, 1.0 / 127.5, -1.0);
    m_ocrNet.setInput(cv::dnn::blobFromImage(input, 1.0, {}, {}, true));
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
    return {text, count ? confidence * 100 / count : 0};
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
        const double scale = static_cast<double>(side) / qMax(rgb.cols, rgb.rows);
        const cv::Size size(qMax(1, qRound(rgb.cols * scale)), qMax(1, qRound(rgb.rows * scale)));
        const cv::Rect content((side - size.width) / 2, (side - size.height) / 2, size.width, size.height);
        cv::Mat padded(side, side, CV_8UC3, cv::Scalar::all(114));
        cv::resize(rgb, padded(content), size);
        m_yoloNet.setInput(cv::dnn::blobFromImage(padded, 1.0 / 255));
        const cv::Mat detections = m_yoloNet.forward();
        CV_Assert(detections.dims == 3 && detections.size[0] == 1 && detections.size[2] == 6 && detections.type() == CV_32F);

        QVariantList items;
        QStringList labels;
        // Rows contain x1, y1, x2, y2 in letterboxed pixels, confidence, and class ID.
        const auto x = [&](float u) { return qBound(0, qRound((u - content.x) * rgb.cols / size.width), rgb.cols); };
        const auto y = [&](float v) { return qBound(0, qRound((v - content.y) * rgb.rows / size.height), rgb.rows); };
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
