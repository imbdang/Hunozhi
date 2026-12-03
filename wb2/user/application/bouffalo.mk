# Component Makefile
#
## These include paths would be exported to project level
COMPONENT_ADD_INCLUDEDIRS := ./ \
                             defines \
                             main_task \
                             msg_task \
                             msg_task/process_data \
                             button_task \
                             audio_task

## not be exported to project level
COMPONENT_PRIV_INCLUDEDIRS :=

## This component's src
COMPONENT_SRCS := task_list.c \
                  main_task/main_task.c \
                  msg_task/msg_task.c \
                  msg_task/process_data/process_data.c \
                  msg_task/process_data/app_volume.c \
                  button_task/button_task.c \
                  button_task/app_button.c \
                  audio_task/audio_task.c

COMPONENT_OBJS := $(patsubst %.c,%.o, $(COMPONENT_SRCS))

COMPONENT_SRCDIRS := ./ \
                     main_task \
                     msg_task \
                     msg_task/process_data \
                     button_task \
                     audio_task
