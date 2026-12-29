//
// Created by kisly on 05.08.2026.
//

#ifndef PER_ENGINE_IMAGE_HPP
#define PER_ENGINE_IMAGE_HPP

#include "../exports/macro.hpp"
#include <memory>
#include <string>

namespace perEngine {

/**
 * @brief Color channel loading mode for images.
 */
enum class IMAGE_LOADER_TYPE : int {
  ORIGINAL = 0,    ///< Load the image with its original number of channels.
  FORCED_RGB = 3,  ///< Force conversion to 3 channels (RGB).
  FORCED_RGBA = 4, ///< Force conversion to 4 channels (RGBA).
};

/**
 * @brief Supported file formats for saving images.
 */
enum class IMAGE_WRITER_FORMAT : int {
  PNG = 0,  ///< PNG format (lossless compression, supports alpha channel).
  JPEG = 1, ///< JPEG format (lossy compression, no alpha channel).
  BMP = 2,  ///< BMP format (uncompressed).
  TGA = 3,  ///< TGA format (Truevision Graphics Adapter).
};

/**
 * @brief Configuration parameters for loading an image.
 */
struct ImageLoaderInfo {
  IMAGE_LOADER_TYPE type =
      IMAGE_LOADER_TYPE::ORIGINAL; ///< Desired channel format.
  std::string path;                ///< File path to the image.
  bool flipVertically = false;     ///< Flip the image vertically upon loading.
};

/**
 * @brief Class for loading images from disk and managing their pixel memory.
 */
class PER_ENGINE_API ImageLoader {
public:
  /**
   * @brief Loads an image from the specified path using default settings.
   * @param path File path to the image.
   * @return A unique pointer to the ImageLoader instance.
   * @throws debug::Logger If the file cannot be opened, is corrupted, or has an
   * unsupported format.
   */
  static std::unique_ptr<ImageLoader> load(const std::string &path);

  /**
   * @brief Loads an image using extended configuration parameters.
   * @param info Structure containing loading settings (path, channels, vertical
   * flip).
   * @return A unique pointer to the ImageLoader instance.
   * @throws debug::Logger If the file cannot be opened, is corrupted, or has an
   * unsupported format.
   */
  static std::unique_ptr<ImageLoader> load(const ImageLoaderInfo &info);

  /**
   * @brief Frees the allocated pixel memory.
   */
  ~ImageLoader();

  /**
   * @brief Returns the width of the loaded image in pixels.
   * @return Image width.
   */
  int getWidth() const;

  /**
   * @brief Returns the height of the loaded image in pixels.
   * @return Image height.
   */
  int getHeight() const;

  /**
   * @brief Returns the number of color channels per pixel (e.g., 3 for RGB, 4
   * for RGBA).
   * @return Number of channels.
   */
  int getChannels() const;

  /**
   * @brief Returns the total size of the image buffer in bytes (width * height
   * * channels * sizeof(unsigned char)).
   * @return Data size in bytes.
   */
  int getSize() const;

  /**
   * @brief Returns a raw pointer to the image pixel array.
   * @warning Memory is owned by the ImageLoader instance and will be freed upon
   * its destruction.
   * @return Pointer to the data buffer (unsigned char*).
   */
  unsigned char *getData() const;

private:
  explicit ImageLoader(const std::string &path);
  explicit ImageLoader(const ImageLoaderInfo &info);

  unsigned char *data = nullptr;
  int width = 0;
  int height = 0;
  int channels = 0;
};

/**
 * @brief Class for saving a pixel buffer to a file on disk.
 */
class PER_ENGINE_API ImageWriter {
public:
  /**
   * @brief Creates a new instance of the image writer.
   * @return A unique pointer to the created ImageWriter object.
   */
  static std::unique_ptr<ImageWriter> create();
  ~ImageWriter() = default;

  /**
   * @brief Sets the compression quality for lossy formats (e.g., JPEG).
   * @param quality Quality value ranging from 1 (lowest) to 100 (highest).
   * Defaults to 90.
   */
  void setQuality(int quality);

  void setImage(const unsigned char *data, int width, int height, int channels);
  void setFormat(const IMAGE_WRITER_FORMAT &format);
  void write(const std::string &path_withoutFileExtension) const;

private:
  ImageWriter() = default;

  const unsigned char *data = nullptr;
  int width = 0;
  int height = 0;
  int channels = 0;
  int quality = 90;
  IMAGE_WRITER_FORMAT format = IMAGE_WRITER_FORMAT::PNG;
};

} // namespace perEngine

#endif // PER_ENGINE_IMAGE_HPP
