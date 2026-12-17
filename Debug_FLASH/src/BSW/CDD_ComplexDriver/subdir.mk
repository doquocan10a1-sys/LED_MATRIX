################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/BSW/CDD_ComplexDriver/Cdd_UartRing.c \
../src/BSW/CDD_ComplexDriver/Cdd_Ws2812.c 

OBJS += \
./src/BSW/CDD_ComplexDriver/Cdd_UartRing.o \
./src/BSW/CDD_ComplexDriver/Cdd_Ws2812.o 

C_DEPS += \
./src/BSW/CDD_ComplexDriver/Cdd_UartRing.d \
./src/BSW/CDD_ComplexDriver/Cdd_Ws2812.d 


# Each subdirectory must supply rules for building sources it contributes
src/BSW/CDD_ComplexDriver/%.o: ../src/BSW/CDD_ComplexDriver/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Standard S32DS C Compiler'
	arm-none-eabi-gcc "@src/BSW/CDD_ComplexDriver/Cdd_UartRing.args" -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


