add_library(kfsw_gpio_ctrl STATIC src/gpio_ctrl.c src/gpio_ctrl_driver.c)
add_library(kfsw::gpio_ctrl ALIAS kfsw_gpio_ctrl)
add_dependencies(kfsw_gpio_ctrl zephyr_generated_headers)
target_include_directories(kfsw_gpio_ctrl PUBLIC include PRIVATE src)
target_link_libraries(kfsw_gpio_ctrl PUBLIC zephyr_interface PRIVATE kfsw::platform kfsw::services)

if(CONFIG_KFSW_GPIO_CTRL)
    target_sources(kfsw_gpio_ctrl PRIVATE parameters/gpio_ctrl_table.c)
endif()

if(CONFIG_KFSW_BUTTON_TEST)
    add_library(kfsw_button_test ALIAS kfsw_gpio_ctrl)
    add_library(kfsw::button_test ALIAS kfsw_gpio_ctrl)
    target_sources(kfsw_gpio_ctrl PRIVATE
        src/button_test.c
        src/button_test_gpio.c
        parameters/button_test_table.c
    )
endif()

# Shell registration sections must be linked even without a direct caller.
if(CONFIG_KFSW_GPIO_CTRL_SHELL OR CONFIG_KFSW_BUTTON_TEST_SHELL)
    zephyr_library_named(kfsw_gpio_ctrl_shell)
    zephyr_library_sources_ifdef(CONFIG_KFSW_GPIO_CTRL_SHELL src/gpio_ctrl_shell.c)
    zephyr_library_sources_ifdef(CONFIG_KFSW_BUTTON_TEST_SHELL src/button_test_shell.c)
    zephyr_library_link_libraries(kfsw::gpio_ctrl)
endif()
