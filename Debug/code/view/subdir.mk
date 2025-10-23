################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../code/view/IPM.c \
../code/view/image_process.c 

COMPILED_SRCS += \
code/view/IPM.src \
code/view/image_process.src 

C_DEPS += \
code/view/IPM.d \
code/view/image_process.d 

OBJS += \
code/view/IPM.o \
code/view/image_process.o 


# Each subdirectory must supply rules for building sources it contributes
code/view/IPM.src: ../code/view/IPM.c code/view/subdir.mk
	cctc -cs --dep-file="$(*F).d" --misrac-version=2004 -D__CPU__=tc26xb "-fD:/car/project/Seekfree_TC264_Opensource_Library/Debug/TASKING_C_C___Compiler-Include_paths__-I_.opt" --iso=99 --c++14 --language=+volatile --exceptions --anachronisms --fp-model=3 -O0 --tradeoff=4 --compact-max-size=200 -g -Wc-w544 -Wc-w557 -Ctc26xb -Y0 -N0 -Z0 -o "$@" "$<"
code/view/IPM.o: code/view/IPM.src code/view/subdir.mk
	astc -Og -Os --no-warnings= --error-limit=42 -o  "$@" "$<"
code/view/image_process.src: ../code/view/image_process.c code/view/subdir.mk
	cctc -cs --dep-file="$(*F).d" --misrac-version=2004 -D__CPU__=tc26xb "-fD:/car/project/Seekfree_TC264_Opensource_Library/Debug/TASKING_C_C___Compiler-Include_paths__-I_.opt" --iso=99 --c++14 --language=+volatile --exceptions --anachronisms --fp-model=3 -O0 --tradeoff=4 --compact-max-size=200 -g -Wc-w544 -Wc-w557 -Ctc26xb -Y0 -N0 -Z0 -o "$@" "$<"
code/view/image_process.o: code/view/image_process.src code/view/subdir.mk
	astc -Og -Os --no-warnings= --error-limit=42 -o  "$@" "$<"

clean: clean-code-2f-view

clean-code-2f-view:
	-$(RM) code/view/IPM.d code/view/IPM.o code/view/IPM.src code/view/image_process.d code/view/image_process.o code/view/image_process.src

.PHONY: clean-code-2f-view

