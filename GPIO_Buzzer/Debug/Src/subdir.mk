################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Src/main.c \
../Src/stm32g0xx_hal_msp.c \
../Src/stm32g0xx_it.c \
../Src/syscalls.c \
../Src/sysmem.c \
../Src/system_stm32g0xx.c 

OBJS += \
./Src/main.o \
./Src/stm32g0xx_hal_msp.o \
./Src/stm32g0xx_it.o \
./Src/syscalls.o \
./Src/sysmem.o \
./Src/system_stm32g0xx.o 

C_DEPS += \
./Src/main.d \
./Src/stm32g0xx_hal_msp.d \
./Src/stm32g0xx_it.d \
./Src/syscalls.d \
./Src/sysmem.d \
./Src/system_stm32g0xx.d 


# Each subdirectory must supply rules for building sources it contributes
Src/%.o Src/%.su Src/%.cyclo: ../Src/%.c Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0plus -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32 -DSTM32G0 -DSTM32G0B1xx -DNUCLEO_G0B1RE -DSTM32G0B1RETx -c -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/BSP/STM32G0xx_Nucleo" -I../Inc -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/CMSIS/Device/ST/STM32G0xx/Include" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc" -I"E:/STM32_TEST/STM32_TEST/cmin1229 ngv main STM32CubeG0-master-STM32CubeG0-master/Drivers/STM32G0xx_HAL_Driver/Inc/Legacy" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Src

clean-Src:
	-$(RM) ./Src/main.cyclo ./Src/main.d ./Src/main.o ./Src/main.su ./Src/stm32g0xx_hal_msp.cyclo ./Src/stm32g0xx_hal_msp.d ./Src/stm32g0xx_hal_msp.o ./Src/stm32g0xx_hal_msp.su ./Src/stm32g0xx_it.cyclo ./Src/stm32g0xx_it.d ./Src/stm32g0xx_it.o ./Src/stm32g0xx_it.su ./Src/syscalls.cyclo ./Src/syscalls.d ./Src/syscalls.o ./Src/syscalls.su ./Src/sysmem.cyclo ./Src/sysmem.d ./Src/sysmem.o ./Src/sysmem.su ./Src/system_stm32g0xx.cyclo ./Src/system_stm32g0xx.d ./Src/system_stm32g0xx.o ./Src/system_stm32g0xx.su

.PHONY: clean-Src

