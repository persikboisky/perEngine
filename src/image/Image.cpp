//
// Created by kisly on 21.11.2026.
//

#include "Image.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <debug/Logger.hpp>
#include <engine/Engine.hpp>
#include <format>
#include <sstream>
#include <stb_image.h>
#include <stb_image_write.h>

namespace perEngine {
std::unique_ptr<ImageLoader> ImageLoader::load(const std::string &path) {
  return std::unique_ptr<ImageLoader>(new ImageLoader(path));
}

std::unique_ptr<ImageLoader> ImageLoader::load(const ImageLoaderInfo &info) {
  return std::unique_ptr<ImageLoader>(new ImageLoader(info));
}

ImageLoader::~ImageLoader() { stbi_image_free(data); }

int ImageLoader::getWidth() const { return width; }

int ImageLoader::getHeight() const { return height; }

int ImageLoader::getChannels() const { return channels; }

int ImageLoader::getSize() const {
  return width * height * channels * sizeof(uint8_t);
}

unsigned char *ImageLoader::getData() const { return data; }

ImageLoader::ImageLoader(const std::string &path) {
  data = stbi_load(path.c_str(), &width, &height, &channels, 0);

  if (!data) {
    const std::string error = stbi_failure_reason();
    std::stringstream ss;
    ss << "Failed to load image: " << path << "\nError info:" << error;
    debug::THROW_ERR(ss);
  }

  if (Engine::isEngineDebugEnabled())
    debug::PRINT_D("Image loaded, path: " + path);
}

ImageLoader::ImageLoader(const ImageLoaderInfo &info) {
  stbi_set_flip_vertically_on_load(info.flipVertically);
  data = stbi_load(info.path.c_str(), &width, &height, &channels,
                   static_cast<int32_t>(info.type));

  if (info.type != IMAGE_LOADER_TYPE::ORIGINAL)
    channels = static_cast<int32_t>(info.type);

  if (!data) {
    const std::string error = stbi_failure_reason();
    std::stringstream ss;
    ss << "Failed to load image: " << info.path << "\nError info:" << error;
    debug::THROW_ERR(ss);
  }

  if (Engine::isEngineDebugEnabled())
    debug::PRINT_D("Image loaded, path: " + info.path);
}

std::unique_ptr<ImageWriter> ImageWriter::create() {
  return std::unique_ptr<ImageWriter>(new ImageWriter());
}

void ImageWriter::setQuality(const int quality) {
  this->quality = quality > 100 ? 100 : quality < 0 ? 0 : quality;
}

void ImageWriter::setImage(const unsigned char *data, const int width,
                           const int height, const int channels) {
  this->width = width;
  this->height = height;
  this->channels = channels;
  this->data = data;
}

void ImageWriter::setFormat(const IMAGE_WRITER_FORMAT &format) {
  this->format = format;
}

void ImageWriter::write(const std::string &path_withoutFileExtension) const {
  switch (format) {
  case IMAGE_WRITER_FORMAT::BMP: {
    const std::string path = path_withoutFileExtension + ".bmp";
    stbi_write_bmp(path.c_str(), width, height, channels, data);
  } break;
  case IMAGE_WRITER_FORMAT::JPEG: {
    const std::string path = path_withoutFileExtension + ".jpeg";
    stbi_write_jpg(path.c_str(), width, height, channels, data, quality);
  } break;
  case IMAGE_WRITER_FORMAT::TGA: {
    const std::string path = path_withoutFileExtension + ".tga";
    stbi_write_bmp(path.c_str(), width, height, channels, data);
  } break;
  case IMAGE_WRITER_FORMAT::PNG:
  default: {
    const int stride = width * channels;
    const std::string path = path_withoutFileExtension + ".png";
    stbi_write_png(path.c_str(), width, height, channels, data, stride);
  } break;
  }
}

} // namespace perEngine
