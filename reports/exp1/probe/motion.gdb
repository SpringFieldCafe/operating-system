set pagination off
set confirm off
set debuginfod enabled off
set print address off
set print thread-events off
set disable-randomization off
set trace-commands on
break motion.h:33
run
print dt
print gear
print distance
next
print distance
finish
print m.background
continue
quit $_exitcode
