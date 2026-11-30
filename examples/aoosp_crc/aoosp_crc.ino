// aoosp_crc.ino - compute and check telegram CRCs
/*****************************************************************************
 * Copyright 2024 by ams OSRAM AG                                            *
 * All rights are reserved.                                                  *
 *                                                                           *
 * IMPORTANT - PLEASE READ CAREFULLY BEFORE COPYING, INSTALLING OR USING     *
 * THE SOFTWARE.                                                             *
 *                                                                           *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS       *
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT         *
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS         *
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT  *
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,     *
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT          *
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,     *
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY     *
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT       *
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE     *
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.      *
 *****************************************************************************/
#include <aoosp.h>       // generic include for whole aoosp lib
//#include <aoosp_crc.h> // specific include for just CRC


/*
DESCRIPTION
This demo computes the CRC of a telegram (byte buffer) twice.
The first time to compute the required CRC for sending a command.
The second time to check the CRC of an incoming response; using the second 
way as described in the notes of aoosp_crc().

This is just a CRC example, no telegrams are sent/received.

HARDWARE
The demo runs on the OSP32 board, no demo board needs to be attached.
In Arduino select board "ESP32S3 Dev Module".
Since this demo does not use any OSP related hardware, any ESP32[S3] will do.

BEHAVIOR
Nothing to be seen, example only computes CRC.

OUTPUT
Welcome to aoosp_crc.ino
crc( A0 07 CF 00 FF 08 88 00 11 08 88[94]) = 94 OK
crc( A0 07 CF 00 FF 08 88 00 11 08 88 94 ) = 00 OK
*/


void check(const uint8_t * buf, int size) {
  // Print buffer and CRC, dropping last byte
  uint8_t crc1 = aoosp_crc(buf, size-1);
  Serial.printf("crc(");
  for( int i=0; i<size-1; i++) Serial.printf(" %02X",buf[i]);
  Serial.printf("[%02X]) = %02X",buf[size-1],crc1);
  int ok2= crc1==buf[size-1];
  Serial.printf(" %s\n", ok2?"OK":"ERROR" );

  // Print buffer and CRC
  uint8_t crc2 = aoosp_crc(buf, size);
  Serial.printf("crc(");
  for( int i=0; i<size; i++) Serial.printf(" %02X",buf[i]);
  Serial.printf(" ) = %02X",crc2);
  int ok1= crc2==0;
  Serial.printf(" %s\n", ok1?"OK":"ERROR" );

  Serial.printf("\n");
}


void setup() {
  Serial.begin(115200);
  Serial.printf("\n\nWelcome to aoosp_crc.ino\n");
}


//const uint8_t tele_reset[]      = { 0xA0, 0x00, 0x00, 0x22 };
//const uint8_t tele_identify []  = { 0xA0, 0x06, 0x07, 0x00, 0x00, 0x00, 0x40, 0xAA };
const uint8_t tele_setpwmchn[]  = { 0xA0, 0x07, 0xCF, 0x00, 0xFF, 0x08, 0x88, 0x00, 0x11, 0x08, 0x88, 0x94 };


void loop() {
//check(tele_reset    , sizeof(tele_reset)     );
//check(tele_identify , sizeof(tele_identify)  );
  check(tele_setpwmchn, sizeof(tele_setpwmchn) );
  delay(5000);
}
