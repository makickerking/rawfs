#include "exiv2/exiv2_wrapper.h" 
#include <exiv2/exiv2.hpp>
#include <iostream>
#include <cstring>
#include <cstdlib> 

extern "C" { 

void log_error(const char* msg) {
    std::cerr << "EXIV2_WRAPPER_ERROR: " << msg << std::endl;
}

unsigned char *exiv2_attach_thumbnail(
    ExifTagValues tagvals,
    const unsigned char *image_buffer,
    size_t image_size,
    const unsigned char* thumb_buffer, 
    size_t thumb_size,
    size_t *output_size) {

    *output_size = 0;
    unsigned char *output_buffer = NULL;

    try {
        auto image(Exiv2::ImageFactory::open(image_buffer, image_size));
        Exiv2::ExifData exifData(image->exifData());        
        
        // --- 1. SET TAGS USING BRACKET NOTATION ---
        // This ensures exiv2 uses the correct EXIF data type
        // based on the tag definition, not the C++ value type.

        // IFD0 Tags
        exifData["Exif.Image.Orientation"] = static_cast<uint16_t>(tagvals.orientation);
        exifData["Exif.Image.XResolution"] = Exiv2::URational(72, 1);
        exifData["Exif.Image.YResolution"] = Exiv2::URational(72, 1);
        exifData["Exif.Image.ResolutionUnit"] = static_cast<uint16_t>(tagvals.res_unit);
        exifData["Exif.Image.YCbCrPositioning"] = static_cast<uint16_t>(1);

        // EXIF SubIFD Tags
        exifData["Exif.Photo.PixelXDimension"] = static_cast<uint32_t>(tagvals.width);
        exifData["Exif.Photo.PixelYDimension"] = static_cast<uint32_t>(tagvals.height);
        exifData["Exif.Photo.ColorSpace"] = static_cast<uint16_t>(tagvals.color_space);

        // Mandatory EXIF Version tags
        const Exiv2::byte exif_version[] = {'0', '2', '3', '1'};
        const Exiv2::byte flashpix_version[] = {'0', '1', '0', '0'};
        exifData["Exif.Photo.ExifVersion"] =
            Exiv2::DataValue(exif_version, sizeof(exif_version));
        exifData["Exif.Photo.FlashpixVersion"] =
            Exiv2::DataValue(flashpix_version, sizeof(flashpix_version));

        // --- 2. ATTACH THUMBNAIL ---
        if (thumb_buffer != NULL && thumb_size > 0) {
            Exiv2::ExifThumb thumb(exifData);
            thumb.setJpegThumbnail(thumb_buffer, thumb_size);
        }

        image->setExifData(exifData);
        image->writeMetadata();
        
        *output_size = image->io().size();
        output_buffer = (unsigned char *) malloc(*output_size);
        Exiv2::DataBuf img(image->io().read(*output_size));
        memcpy(output_buffer, img.data(), *output_size);
        image->io().close();
        
        return output_buffer;
    } 
    catch (const Exiv2::Error& e) {
        log_error((std::string("Exiv2 Error: ") + e.what()).c_str());
        return NULL;
    }
}

} // extern "C"
