add_definitions(-DSTBIW_WINDOWS_UTF8)
set(imgdecoder-stb_header
	imgdecoder-stb.h
	${SOUI_ROOT_DIR}/third-part/stb/stb_image.h
    ${SOUI_ROOT_DIR}/third-part/pbl_aupng/include/upng.h
)

set(imgdecoder-stb_src
    imgdecoder-stb.cpp
)

source_group("Header Files" FILES ${imgdecoder-stb_header})
source_group("Source Files" FILES ${imgdecoder-stb_src})

if (NOT SOUI_ENABLE_COM_LIB)
    set (imgdecoder-stb_src  ${imgdecoder-stb_src} imgdecoder-stb.rc)
    add_library(imgdecoder-stb SHARED ${imgdecoder-stb_src} ${imgdecoder-stb_header})
else()
    add_library(imgdecoder-stb STATIC ${imgdecoder-stb_src} ${imgdecoder-stb_header})
    target_compile_definitions(imgdecoder-stb
      PUBLIC SOUI_IMAGE_DECODER_USE_STB_STATIC
    )
endif()
target_link_libraries(imgdecoder-stb utilities4 aupng)
if(SOUI_ENABLE_COM_LIB)
    set(COM_DEP_LIBS ${COM_DEP_LIBS} aupng CACHE INTERNAL "com_dep_libs")
endif()

target_compile_definitions(imgdecoder-stb
  PUBLIC SOUI_IMAGE_DECODER_USE_STB
)
if(SOUI_MINI)
    # mini 模式仅保留 PNG/APNG 读写，避免 stb_image 的 JPEG/GIF/BMP/TGA 等体积开销。
    target_compile_definitions(imgdecoder-stb PRIVATE
        STBI_NO_JPEG STBI_NO_BMP STBI_NO_PSD STBI_NO_TGA STBI_NO_GIF
        STBI_NO_HDR STBI_NO_PIC STBI_NO_PNM STBI_NO_WEBP)
endif()

target_include_directories(imgdecoder-stb
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
  PRIVATE ${SOUI_ROOT_DIR}/utilities/include
  PRIVATE ${SOUI_ROOT_DIR}/SOUI/include
  PRIVATE ${SOUI_ROOT_DIR}/third-part/stb
  PRIVATE ${SOUI_ROOT_DIR}/third-part/pbl_aupng/include
)

set(COM_LIBS ${COM_LIBS} imgdecoder-stb CACHE INTERNAL "com_lib")
set_target_properties (imgdecoder-stb PROPERTIES
    FOLDER components/imgdecoder
)

install(TARGETS imgdecoder-stb
    RUNTIME DESTINATION bin/$<CONFIG>
    LIBRARY DESTINATION lib/$<CONFIG>
    ARCHIVE DESTINATION lib/$<CONFIG>
)
