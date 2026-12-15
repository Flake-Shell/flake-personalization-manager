/* Copyright (C) 2026 CharOfString <root@charofstring.cc>
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <https://www.gnu.org/licenses/>.
 * ----------------------------------------------------------------------------
 * Implementation of the Material Design color manager.
 */

#include "src/material_color_manager/material_color_manager.h"

#include <QImage>
#include <QString>

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "absl/log/absl_log.h"

#include "lib/material-color-utilities/cpp/quantize/celebi.h"
#include "lib/material-color-utilities/cpp/score/score.h"

namespace flake {
namespace personalization {
namespace manager {

namespace {
constexpr int KMaxImageSize = 128;
constexpr uint16_t KMaxColors = 128;

// Formats an ARGB color as an uppercase "#RRGGBB" string.
std::string FormatHexColor(material_color_utilities::Argb argb) {
  std::ostringstream stream;
  stream << "#" << std::uppercase << std::hex << std::setw(6)
         << std::setfill('0') << (argb & 0xFFFFFFU);
  return stream.str();
}
}  // namespace

std::string MaterialColorManager::GetSeedColorFromImage(
    std::string image_path) {
  std::string default_fallback = "#2196F3";
  if (image_path.empty()) {
    ABSL_LOG(ERROR) << "Image path is empty";
    return default_fallback;
  }

  QImage image(QString::fromStdString(image_path));
  if (image.isNull()) {
    ABSL_LOG(ERROR) << "Failed to load image: " << image_path;
    return default_fallback;
  }

  image = image.convertToFormat(QImage::Format_ARGB32);
  if (image.width() > KMaxImageSize || image.height() > KMaxImageSize) {
    image = image.scaled(KMaxImageSize, KMaxImageSize, Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
  }

  std::vector<material_color_utilities::Argb> pixels;
  pixels.reserve(static_cast<std::size_t>(image.width()) *
                 static_cast<std::size_t>(image.height()));
  for (int y = 0; y < image.height(); ++y) {
    for (int x = 0; x < image.width(); ++x) {
      QRgb pixel = image.pixel(x, y);
      if (qAlpha(pixel) == 0) {
        continue;
      }
      pixels.push_back(static_cast<material_color_utilities::Argb>(pixel));
    }
  }

  if (pixels.empty()) {
    ABSL_LOG(ERROR) << "Image contains no visible pixels: " << image_path;
    return default_fallback;
  }

  material_color_utilities::QuantizerResult result =
      material_color_utilities::QuantizeCelebi(pixels, KMaxColors);
  material_color_utilities::ScoreOptions options;
  options.desired = 1;
  std::vector<material_color_utilities::Argb> ranked =
      material_color_utilities::RankedSuggestions(result.color_to_count,
                                                  options);
  if (ranked.empty()) {
    ABSL_LOG(ERROR) << "Failed to rank colors for image: " << image_path;
    return default_fallback;
  }
  return FormatHexColor(ranked.front());
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
