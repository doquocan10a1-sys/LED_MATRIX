################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/MCAL/Dio_Wrapper.c \
../src/MCAL/Gpt_Wrapper.c \
../src/MCAL/Mcu_Wrapper.c \
../src/MCAL/Port_Wrapper.c \
../src/MCAL/Uart_Wrapper.c 

OBJS += \
./src/MCAL/Dio_Wrapper.o \
./src/MCAL/Gpt_Wrapper.o \
./src/MCAL/Mcu_Wrapper.o \
./src/MCAL/Port_Wrapper.o \
./src/MCAL/Uart_Wrapper.o 

C_DEPS += \
./src/MCAL/Dio_Wrapper.d \
./src/MCAL/Gpt_Wrapper.d \
./src/MCAL/Mcu_Wrapper.d \
./src/MCAL/Port_Wrapper.d \
./src/MCAL/Uart_Wrapper.d 


# Each subdirectory must supply rules for building sources it contributes
src/MCAL/%.o: ../src/MCAL/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Standard S32DS C Compiler'
	arm-none-eabi-gcc "@src/MCAL/Dio_Wrapper.args" -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


