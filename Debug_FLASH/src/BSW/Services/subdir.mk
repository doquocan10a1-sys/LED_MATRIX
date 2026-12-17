################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/BSW/Services/Detech.c \
../src/BSW/Services/EcuM.c \
../src/BSW/Services/Os_Tiny.c 

OBJS += \
./src/BSW/Services/Detech.o \
./src/BSW/Services/EcuM.o \
./src/BSW/Services/Os_Tiny.o 

C_DEPS += \
./src/BSW/Services/Detech.d \
./src/BSW/Services/EcuM.d \
./src/BSW/Services/Os_Tiny.d 


# Each subdirectory must supply rules for building sources it contributes
src/BSW/Services/%.o: ../src/BSW/Services/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Standard S32DS C Compiler'
	arm-none-eabi-gcc "@src/BSW/Services/Detech.args" -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


