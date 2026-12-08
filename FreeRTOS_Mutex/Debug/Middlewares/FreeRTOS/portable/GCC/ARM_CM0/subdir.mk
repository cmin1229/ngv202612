################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.c 

OBJS += \
./Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.o 

C_DEPS += \
./Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/FreeRTOS/portable/GCC/ARM_CM0/%.o Middlewares/FreeRTOS/portable/GCC/ARM_CM0/%.su Middlewares/FreeRTOS/portable/GCC/ARM_CM0/%.cyclo: ../Middlewares/FreeRTOS/portable/GCC/ARM_CM0/%.c Middlewares/FreeRTOS/portable/GCC/ARM_CM0/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32 -DSTM32G0 -DSTM32G0B1xx -DNUCLEO_G0B1RE -DSTM32G0B1RETx -c -I../Inc -I../Middlewares/FreeRTOS/include -I../Middlewares/FreeRTOS/portable/GCC/ARM_CM0 -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Device/ST/STM32G0xx/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc/Legacy" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Middlewares-2f-FreeRTOS-2f-portable-2f-GCC-2f-ARM_CM0

clean-Middlewares-2f-FreeRTOS-2f-portable-2f-GCC-2f-ARM_CM0:
	-$(RM) ./Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.cyclo ./Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.d ./Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.o ./Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.su

.PHONY: clean-Middlewares-2f-FreeRTOS-2f-portable-2f-GCC-2f-ARM_CM0

