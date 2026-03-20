set(src_dirs
        led
        exti
        timer
        myuart
        camera
        wifista
        wifiap)

set(include_dirs
        led
        exti
        timer
        myuart
        camera
        wifista
        wifiap)

set(requires
        esp_timer 
        driver
        esp32-camera
        esp_wifi)

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error=format=-Wno-format)