#!/bin/sh
# g++ that also stops a test on memory errors, leaks and undefined
# behaviour. Use it in place of the normal compiler:
#   python3 tools/test.py --cxx "$PWD/tools/sanitize_cxx.sh"
exec g++ -g -fsanitize=address,undefined -fno-sanitize-recover=all "$@"
