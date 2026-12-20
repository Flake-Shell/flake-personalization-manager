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
#include "src/config_manager/config_manager.h"

namespace flake {
namespace personalization {
namespace manager {

namespace {
constexpr int KMaxImageSize = 128;
constexpr uint16_t KMaxColors = 128;
constexpr char KDefaultSeedColor[] = "#2196F3";
constexpr char KConfigGroup[] = "material_color";
constexpr char KSeedColorKey[] = "seed_color";
constexpr char KVariantKey[] = "variant";
constexpr char KDefaultVariant[] = "tonal-spot";

// Returns the canonical variant name, or an empty string for an invalid name.
std::string CanonicalVariant(const std::string& variant) {
  std::string key;
  for (char character : variant) {
    if (character == '-' || character == '_' || character == ' ') {
      continue;
    }
    if (character >= 'A' && character <= 'Z') {
      character = static_cast<char>((character - 'A') + 'a');
    }
    key.push_back(character);
  }
  if (key == "tonalspot") {
    return "tonal-spot";
  }
  if (key == "content") {
    return "content";
  }
  if (key == "expressive") {
    return "expressive";
  }
  if (key == "fidelity") {
    return "fidelity";
  }
  if (key == "fruitsalad") {
    return "fruit-salad";
  }
  if (key == "monochrome") {
    return "monochrome";
  }
  if (key == "neutral") {
    return "neutral";
  }
  if (key == "vibrant") {
    return "vibrant";
  }
  if (key == "rainbow") {
    return "rainbow";
  }
  return "";
}

// Formats an ARGB color as an uppercase "#RRGGBB" string.
std::string FormatHexColor(material_color_utilities::Argb argb) {
  std::ostringstream stream;
  stream << "#" << std::uppercase << std::hex << std::setw(6)
         << std::setfill('0') << (argb & 0xFFFFFFU);
  return stream.str();
}

// Extracts a seed color from an image file. Returns false on failure.
bool TryGetSeedColorFromImage(const std::string& image_path,
                              std::string* seed_color) {
  if (image_path.empty()) {
    ABSL_LOG(ERROR) << "Image path is empty";
    return false;
  }

  QImage image(QString::fromStdString(image_path));
  if (image.isNull()) {
    ABSL_LOG(ERROR) << "Failed to load image: " << image_path;
    return false;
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
    return false;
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
    return false;
  }
  *seed_color = FormatHexColor(ranked.front());
  return true;
}
}  // namespace

MaterialColorManager::MaterialColorManager(ConfigManager* config)
    : config_(config) {}

bool MaterialColorManager::Initialize() {
  if (config_ == nullptr) {
    return false;
  }
  seed_color_ = config_->GetString(KConfigGroup, KSeedColorKey, "");
  std::string variant =
      config_->GetString(KConfigGroup, KVariantKey, KDefaultVariant);
  std::string canonical = CanonicalVariant(variant);
  if (canonical.empty()) {
    canonical = KDefaultVariant;
  }
  variant_ = canonical;

  bool variant_saved =
      config_->SetString(KConfigGroup, KVariantKey, variant_);
  if (!variant_saved) {
    return false;
  }

  if (!seed_color_.empty()) {
    return config_->SetString(KConfigGroup, KSeedColorKey, seed_color_);
  }
  return true;
}

std::string MaterialColorManager::GetSeedColorFromImage(
    std::string image_path) {
  std::string seed_color;
  if (!TryGetSeedColorFromImage(image_path, &seed_color)) {
    return KDefaultSeedColor;
  }
  return seed_color;
}

bool MaterialColorManager::SetSeedFromImage(std::string image_path) {
  std::string seed_color;
  if (!TryGetSeedColorFromImage(image_path, &seed_color)) {
    return false;
  }
  seed_color_ = seed_color;
  if (config_ != nullptr) {
    return config_->SetString(KConfigGroup, KSeedColorKey, seed_color_);
  }
  return true;
}

std::string MaterialColorManager::GetSeedColor() const {
  return seed_color_;
}

bool MaterialColorManager::SetVariant(const std::string& variant) {
  std::string canonical = CanonicalVariant(variant);
  if (canonical.empty()) {
    return false;
  }
  variant_ = canonical;
  if (config_ != nullptr) {
    return config_->SetString(KConfigGroup, KVariantKey, variant_);
  }
  return true;
}

std::string MaterialColorManager::GetVariant() const {
  return variant_;
}

}  // namespace manager
}  // namespace personalization
}  // namespace flake
