savedcmd_queue_driver.mod := printf '%s\n'   queue_driver.o | awk '!x[$$0]++ { print("./"$$0) }' > queue_driver.mod
