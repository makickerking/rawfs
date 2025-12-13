#include "exiv2/exiv2_wrapper.h" 
#include <exiv2/exiv2.hpp>
#include <iostream>
#include <cstring>
#include <cstdlib> 

extern "C" { 

// Assume ExifTagValues is defined in exiv2_wrapper.h
// typedef struct { ... } ExifTagValues;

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
        
        // --- 1. SET TAGS: FIX: USE 'new' AND EXPLICIT VALUE CONSTRUCTORS ---
        
        // IFD0 Tags 
        // Orientation: new Exiv2::ShortValue
        exifData.add(Exiv2::ExifKey("Exif.Image.Orientation"), 
                      new Exiv2::ShortValue(tagvals.orientation)); 

        // XResolution: new Exiv2::RationalValue
        exifData.add(Exiv2::ExifKey("Exif.Image.XResolution"), 
                      new Exiv2::RationalValue(Exiv2::Rational(72, 1))); 

        // YResolution: new Exiv2::RationalValue
        exifData.add(Exiv2::ExifKey("Exif.Image.YResolution"), 
                      new Exiv2::RationalValue(Exiv2::Rational(72, 1))); 

        // ResolutionUnit: new Exiv2::ShortValue
        exifData.add(Exiv2::ExifKey("Exif.Image.ResolutionUnit"), 
                      new Exiv2::ShortValue(tagvals.res_unit)); 

        // YCbCrPositioning: new Exiv2::ShortValue
        exifData.add(Exiv2::ExifKey("Exif.Image.YCbCrPositioning"), 
                      new Exiv2::ShortValue(1)); 

        // SubIFD Tags 
        // PixelXDimension: new Exiv2::LongValue
        exifData.add(Exiv2::ExifKey("Exif.Photo.PixelXDimension"), 
                      new Exiv2::LongValue(tagvals.width));

        // PixelYDimension: new Exiv2::LongValue
        exifData.add(Exiv2::ExifKey("Exif.Photo.PixelYDimension"), 
                      new Exiv2::LongValue(tagvals.height));
        
        // ColorSpace: new Exiv2::ShortValue
        exifData.add(Exiv2::ExifKey("Exif.Photo.ColorSpace"), 
                      new Exiv2::ShortValue(tagvals.color_space)); 
        
        // --- 2. ATTACH THUMBNAIL (MODERN API) ---
        if (thumb_buffer != NULL && thumb_size > 0) {
            Exiv2::ExifThumb thumb(exifData);
            thumb.setJpegThumbnail(thumb_buffer, thumb_size);
            Exiv2::DataBuf thumbnail_data(thumb_size); 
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