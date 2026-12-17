################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/APPLICATION/Swc_AdbFusion.c \
../src/APPLICATION/Swc_CamMgr.c \
../src/APPLICATION/Swc_LidarMgr.c \
../src/APPLICATION/Swc_ModeCtrl.c 

OBJS += \
./src/APPLICATION/Swc_AdbFusion.o \
./src/APPLICATION/Swc_CamMgr.o \
./src/APPLICATION/Swc_LidarMgr.o \
./src/APPLICATION/Swc_ModeCtrl.o 

C_DEPS += \
./src/APPLICATION/Swc_AdbFusion.d \
./src/APPLICATION/Swc_CamMgr.d \
./src/APPLICATION/Swc_LidarMgr.d \
./src/APPLICATION/Swc_ModeCtrl.d 


# Each subdirectory must supply rules for building sources it contributes
src/APPLICATION/%.o: ../src/APPLICATION/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Standard S32DS C Compiler'
	arm-none-eabi-gcc "@src/APPLICATION/Swc_AdbFusion.args" -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


