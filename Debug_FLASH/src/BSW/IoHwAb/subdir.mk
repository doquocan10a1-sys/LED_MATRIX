################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/BSW/IoHwAb/IoHwAb.c 

OBJS += \
./src/BSW/IoHwAb/IoHwAb.o 

C_DEPS += \
./src/BSW/IoHwAb/IoHwAb.d 


# Each subdirectory must supply rules for building sources it contributes
src/BSW/IoHwAb/%.o: ../src/BSW/IoHwAb/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Standard S32DS C Compiler'
	arm-none-eabi-gcc "@src/BSW/IoHwAb/IoHwAb.args" -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


