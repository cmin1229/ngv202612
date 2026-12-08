################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
E:/STM32_TEST/STM32_TEST/cmin1229\ ngv\ main\ STM32CubeG0-master-STM32CubeG0-master/Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.c 

OBJS += \
./Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.o 

C_DEPS += \
./Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.d 


# Each subdirectory must supply rules for building sources it contributes
Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.o: E:/STM32_TEST/STM32_TEST/cmin1229\ ngv\ main\ STM32CubeG0-master-STM32CubeG0-master/Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.c Drivers/BSP/STM32G0xx_Nucleo/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32 -DSTM32G0 -DSTM32G0B1xx -DNUCLEO_G0B1RE -DSTM32G0B1RETx -c -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/BSP/STM32G0xx_Nucleo" -I../Inc -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Device/ST/STM32G0xx/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc/Legacy" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Drivers-2f-BSP-2f-STM32G0xx_Nucleo

clean-Drivers-2f-BSP-2f-STM32G0xx_Nucleo:
	-$(RM) ./Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.cyclo ./Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.d ./Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.o ./Drivers/BSP/STM32G0xx_Nucleo/stm32g0xx_nucleo.su

.PHONY: clean-Drivers-2f-BSP-2f-STM32G0xx_Nucleo

