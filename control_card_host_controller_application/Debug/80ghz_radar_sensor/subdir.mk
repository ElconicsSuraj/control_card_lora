################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
CPP_SRCS += \
../80ghz_radar_sensor/80ghz_radar_sensor.cpp 

OBJS += \
./80ghz_radar_sensor/80ghz_radar_sensor.o 

CPP_DEPS += \
./80ghz_radar_sensor/80ghz_radar_sensor.d 


# Each subdirectory must supply rules for building sources it contributes
80ghz_radar_sensor/%.o 80ghz_radar_sensor/%.su 80ghz_radar_sensor/%.cyclo: ../80ghz_radar_sensor/%.cpp 80ghz_radar_sensor/subdir.mk
	arm-none-eabi-g++ "$<" -mcpu=cortex-m7 -std=gnu++14 -g3 -DDEBUG -DUSE_PWR_LDO_SUPPLY -DUSE_HAL_DRIVER -DSTM32H7A3xx -c -I../Core/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc -I../Drivers/STM32H7xx_HAL_Driver/Inc/Legacy -I../Middlewares/Third_Party/FreeRTOS/Source/include -I../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS -I../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F -I../Drivers/CMSIS/Device/ST/STM32H7xx/Include -I../Drivers/CMSIS/Include -I"E:/ANTZ_Systems/100_Acre_VIC_Water_Level_Monitoring_Control_Card/control_card_host_controller_application/usart_wrapper" -I"E:/ANTZ_Systems/100_Acre_VIC_Water_Level_Monitoring_Control_Card/control_card_host_controller_application/mutex_t" -I"E:/ANTZ_Systems/100_Acre_VIC_Water_Level_Monitoring_Control_Card/control_card_host_controller_application/semaphore" -I"E:/ANTZ_Systems/100_Acre_VIC_Water_Level_Monitoring_Control_Card/control_card_host_controller_application/80ghz_radar_sensor" -O0 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti -fno-use-cxa-atexit -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv5-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-80ghz_radar_sensor

clean-80ghz_radar_sensor:
	-$(RM) ./80ghz_radar_sensor/80ghz_radar_sensor.cyclo ./80ghz_radar_sensor/80ghz_radar_sensor.d ./80ghz_radar_sensor/80ghz_radar_sensor.o ./80ghz_radar_sensor/80ghz_radar_sensor.su

.PHONY: clean-80ghz_radar_sensor

