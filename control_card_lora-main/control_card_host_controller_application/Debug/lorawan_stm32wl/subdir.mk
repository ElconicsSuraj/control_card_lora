################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../lorawan_stm32wl/lorawan_stm32wl.cpp 

OBJS += \
./lorawan_stm32wl/lorawan_stm32wl.o 

CPP_DEPS += \
./lorawan_stm32wl/lorawan_stm32wl.d 


# Each subdirectory must supply rules for building sources it contributes
lorawan_stm32wl/%.o lorawan_stm32wl/%.su lorawan_stm32wl/%.cyclo: ../lorawan_stm32wl/%.cpp lorawan_stm32wl/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m7 -std=gnu++14 -g3 -DDEBUG -DUSE_PWR_LDO_SUPPLY -DUSE_HAL_DRIVER -DSTM32H7A3xx -c -I../Core/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/usart_wrapper" -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/mutex_t" -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/semaphore" -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/gpio" -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/radar_sensor" -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/lorawan_stm32wl" -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/external_eeprom" -I"C:/Users/Admin/Downloads/control_card_lora-main/control_card_lora-main/control_card_host_controller_application/i2c" -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-lorawan_stm32wl

clean-lorawan_stm32wl:
	-$(RM) ./lorawan_stm32wl/lorawan_stm32wl.cyclo ./lorawan_stm32wl/lorawan_stm32wl.d ./lorawan_stm32wl/lorawan_stm32wl.o ./lorawan_stm32wl/lorawan_stm32wl.su

.PHONY: clean-lorawan_stm32wl

