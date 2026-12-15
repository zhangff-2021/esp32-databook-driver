idf_component_register(
    SRCS "main.c" "uart_reg_lab.c" "i2c_reg_scan.c"
    INCLUDE_DIRS "."
    REQUIRES databook_uart databook_i2c
)
