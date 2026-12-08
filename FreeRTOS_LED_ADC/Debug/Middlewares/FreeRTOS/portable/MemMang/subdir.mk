################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Middlewares/FreeRTOS/portable/MemMang/heap_4.c 

OBJS += \
./Middlewares/FreeRTOS/portable/MemMang/heap_4.o 

C_DEPS += \
./Middlewares/FreeRTOS/portable/MemMang/heap_4.d 


# Each subdirectory must supply rules for building sources it contributes
Middlewares/FreeRTOS/portable/MemMang/%.o Middlewares/FreeRTOS/portable/MemMang/%.su Middlewares/FreeRTOS/portable/MemMang/%.cyclo: ../Middlewares/FreeRTOS/portable/MemMang/%.c Middlewares/FreeRTOS/portable/MemMang/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32 -DSTM32G0 -DSTM32G0B1xx -DNUCLEO_G0B1RE -DSTM32G0B1RETx -c -I../Inc -I../Middlewares/FreeRTOS/include -I../Middlewares/FreeRTOS/portable/GCC/ARM_CM0 -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Device/ST/STM32G0xx/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc/Legacy" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Middlewares-2f-FreeRTOS-2f-portable-2f-MemMang

clean-Middlewares-2f-FreeRTOS-2f-portable-2f-MemMang:
	-$(RM) ./Middlewares/FreeRTOS/portable/MemMang/heap_4.cyclo ./Middlewares/FreeRTOS/portable/MemMang/heap_4.d ./Middlewares/FreeRTOS/portable/MemMang/heap_4.o ./Middlewares/FreeRTOS/portable/MemMang/heap_4.su

.PHONY: clean-Middlewares-2f-FreeRTOS-2f-portable-2f-MemMang

