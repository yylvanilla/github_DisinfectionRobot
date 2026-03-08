set(src_dirs
        led
        exti
        timer
        myuart
        cemera)

set(include_dirs
        led
        exti
        timer
        myuart
        cemera)

set(requires
        esp_timer 
        driver
        esp32-cemera)

idf_component_register(SRC_DIRS ${src_dirs} INCLUDE_DIRS ${include_dirs} REQUIRES ${requires})

component_compile_options(-ffast-math -O3 -Wno-error=format=-Wno-format)