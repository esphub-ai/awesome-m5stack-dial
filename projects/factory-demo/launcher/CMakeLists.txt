# Build the official M5Stack Dial user demo from immutable upstream source.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(dial_demo
        URL https://codeload.github.com/m5stack/M5Dial-UserDemo/tar.gz/fda2374e1eca7f3506900d796610e8fb08e3f2d5
        URL_HASH SHA256=5450a299b5015d307bbb5653f99baf05af4d7614bde44ccd4352666fa4b0a482
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(dial_demo)
    if(NOT dial_demo_POPULATED)
        FetchContent_Populate(dial_demo)
    endif()

    set(demo "${dial_demo_SOURCE_DIR}/main")
    set(comps "${dial_demo_SOURCE_DIR}/components")
    set(lgfx "${comps}/LovyanGFX")
    set(lvgl "${comps}/lvgl")

    file(GLOB_RECURSE hal_sources "${demo}/hal/*.c" "${demo}/hal/*.cpp")
    file(GLOB_RECURSE app_sources "${demo}/apps/*.c" "${demo}/apps/*.cpp")
    file(GLOB lgfx_sources
        "${lgfx}/src/lgfx/Fonts/efont/*.c"
        "${lgfx}/src/lgfx/Fonts/IPA/*.c"
        "${lgfx}/src/lgfx/utility/*.c"
        "${lgfx}/src/lgfx/v0/*.cpp"
        "${lgfx}/src/lgfx/v0/panel/*.cpp"
        "${lgfx}/src/lgfx/v0/platforms/*.cpp"
        "${lgfx}/src/lgfx/v0/touch/*.cpp"
        "${lgfx}/src/lgfx/v1/*.cpp"
        "${lgfx}/src/lgfx/v1/misc/*.cpp"
        "${lgfx}/src/lgfx/v1/panel/*.cpp"
        "${lgfx}/src/lgfx/v1/platforms/arduino_default/*.cpp"
        "${lgfx}/src/lgfx/v1/platforms/esp32/*.cpp"
        "${lgfx}/src/lgfx/v1/platforms/esp32s3/Bus_Parallel8.cpp"
        "${lgfx}/src/lgfx/v1/platforms/esp32s3/Bus_Parallel16.cpp"
        "${lgfx}/src/lgfx/v1/touch/*.cpp"
    )
    file(GLOB_RECURSE lvgl_sources
        "${lvgl}/src/*.c"
        "${lvgl}/demos/widgets/*.c"
        "${lvgl}/demos/keypad_encoder/*.c"
        "${lvgl}/demos/benchmark/*.c"
        "${lvgl}/demos/stress/*.c"
    )

    set(sources
        "${demo}/main.cpp"
        ${hal_sources}
        ${app_sources}
        "${comps}/esp-idf-rc522/rc522.c"
        ${lgfx_sources}
        ${lvgl_sources}
    )

    set_source_files_properties("${demo}/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=factory_demo_main")

    set(includes
        "${demo}"
        "${demo}/hal"
        "${demo}/apps"
        "${comps}"
        "${comps}/esp-idf-rc522"
        "${lgfx}/src"
        "${lvgl}"
        "${lvgl}/src"
        "${lvgl}/demos"
        "${lvgl}/examples"
    )
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES eh_agent driver esp_adc esp_wifi esp_netif esp_event esp_timer esp_lcd esp_pm efuse
        bt lwip nvs_flash esp_system freertos espressif__led_strip
)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        ENABLE_FACTORY_TEST
        FACTORY_TEST_WIFI_SSID="?"
        FACTORY_TEST_WIFI_PASSWORD="?"
        "GUI_FONT_CN_BIG=&fonts::efontCN_24"
        "GUI_FONT_CN_SMALL=&fonts::efontCN_16_b"
        LV_CONF_INCLUDE_SIMPLE
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE
        -Wno-format
        -Wno-missing-field-initializers
        -Wno-unused-variable
        -Wno-unused-function
    )
endif()
