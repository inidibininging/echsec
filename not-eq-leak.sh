#!/bin/bash
valgrind -s --leak-check=full \
  --show-leak-kinds=all \
  --track-origins=yes \
  ./echsec not-eq-test.echse
