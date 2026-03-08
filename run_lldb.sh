#!/bin/bash
export DYLD_INSERT_LIBRARIES=./memwatch.dylib
export DYLD_FORCE_FLAT_NAMESPACE=1
lldb --batch -o 'run' -o 'bt' -k 'bt' -k 'quit' -- ./test_program > crash_bt.txt 2>&1
