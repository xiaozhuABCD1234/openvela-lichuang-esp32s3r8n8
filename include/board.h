/****************************************************************************
 * vendor/lichuang-esp32s3r8n8/boards/esp32s3/lichuang-esp32s3r8n8/include/board.h
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

#ifndef __VENDOR_LICHUANG_ESP32S3R8N8_BOARD_INCLUDE_BOARD_H
#define __VENDOR_LICHUANG_ESP32S3R8N8_BOARD_INCLUDE_BOARD_H

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Clocking *****************************************************************/

/* The board is fitted with a 40MHz crystal */

#define BOARD_XTAL_FREQUENCY    40000000

#ifdef CONFIG_ESP32S3_DEFAULT_CPU_FREQ_MHZ
#  define BOARD_CLOCK_FREQUENCY (CONFIG_ESP32S3_DEFAULT_CPU_FREQ_MHZ * 1000000)
#else
#  define BOARD_CLOCK_FREQUENCY 80000000
#endif

/* LED definitions **********************************************************/

/* Define how many LEDs this board has (needed by userleds) */

#define BOARD_NLEDS             1

/* GPIO pins used by the GPIO Subsystem */

/* Total 24 GPIOs registered as /dev/gpioN:
 *   GPIO48 (LED) + left GPIO01,04-14 + right GPIO15-18,21,38-42,47
 */

#define BOARD_NGPIOOUT    24
#define BOARD_NGPIOIN     0
#define BOARD_NGPIOINT    0

#endif /* __VENDOR_LICHUANG_ESP32S3R8N8_BOARD_INCLUDE_BOARD_H */
