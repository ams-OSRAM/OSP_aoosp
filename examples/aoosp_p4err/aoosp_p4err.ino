// aoosp_p4err.ino - test ping for error telegrams (p4errbidir, p4errloop)
/*****************************************************************************
 * Copyright 2026 by ams OSRAM AG                                            *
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
#include <aospi.h>
#include <aoosp.h>


/*
DESCRIPTION
This demo shows how the p4err telegrams (p4errbidir, p4errloop) behave. In a 
nutshell: these telegrams ping all nodes in a chain, the first one that is in 
error responds. If none is in error, the last node responds with an ok. These
telegrams use the serial cast mechanism.

A node is said to be in error when one of the 6 LS bits of its STATUS 
register is set and if those bits are tagged as fail safe in the 6 LS 
bits of SETUP.

Some observations
- P4ERRBIDIR and P4ERRLOOP work identically when an INIT has been sent. 
  Both telegrams cause a response with the direction set with INIT, 
  not the direction suggested by the P4ERR telegram.
- When there was no INIT yet, then the response does use the direction 
  from P4ERR.
- When a telegram with a wrong CRC is sent to node X, all nodes before X
  do forward the telegram, but also go into CRC error themselves.
- When a P4ERRXXX is sent, this is an implicit read of the STATUS register, 
  which clears the error flags (the "clear on read" behavior of STATUS).
- After a RESET telegram, all nodes are in error (overvoltage condition).
- Do not understand the datasheet statement "The command shall be used with 
  the address of the first device of the chain only. Using an address from a 
  unit in the middle of the chain might lead to unpredictable behavior".
  In case there has been no INIT, how to satisfy this requirement?
  When there was an INIT it seems to work as expected.

HARDWARE
The demo should run on the OSP32 board; with a SAIDlooker board in loop back.
In Arduino select board "ESP32S3 Dev Module".

BEHAVIOR
All triplets are red, or off if the SAID that drives them is in error

OUTPUT
Welcome to aoosp_p4err.ino
version: result 0.6.0 spi 2.0.0 osp 0.10.0
spi: init(MCU-B)
osp: init

// chain is RESET
// dirmux set to loop
p4errloop  from 001: has error 10/unintialized-tV-clou
// EXPECT  from 001: has error 10/unintialized-tV-clou
// nodes come out of reset with 'overvoltage condition' flag set
// first node sends error response over sio2 (=loop=forward)

// dirmux set to bidir
p4errbidir from 001: has error 10/unintialized-tV-clou
// EXPECT  from 001: has error 10/unintialized-tV-clou
// nodes come out of reset with 'overvoltage condition' flag set
// first node sends error response over sio1 (=bidir=backward)

// chain is INITBIDIR, CLRERROR, GOACTIVE and SETPWMCHN(red)
p4errbidir from 005: no errors in chain
// EXPECT  from 005: no errors in chain
// no errors trigered yet, last node (005) flags ok

// node 004 is SETUP for CRC checking but not yet trapping
// send tele to 004 with error in CRC
p4errbidir from 005: no errors in chain
// EXPECT  from 005: no errors in chain
// trapping not enabled means P4ERR doesn't see error, last node (005) flags ok

// node 004 is SETUP for CRC checking and trapping
// send tele to 004 with error in CRC
p4errbidir from 004: has error 48/sleep-tv-Clou
// EXPECT  from 004: has error 48/sleep-tv-Clou
// with trapping enabled node 004 responds with CRC error

// node 002 is now also SETUP for CRC checking and trapping
// send tele to 004 with error in CRC - node 002 forwards but also goes into CRC error
p4errbidir from 002: has error 48/sleep-tv-Clou
// EXPECT  from 002: has error 48/sleep-tv-Clou
// 002 and 004 are in CRC error, but first one responds

// no new action
p4errbidir from 004: has error 48/sleep-tv-Clou
// EXPECT  from 004: has error 48/sleep-tv-Clou
// 002 got its error cleared by previous P4ERRBIDIR (clear on read), 004 responds

// no new action
p4errbidir from 005: no errors in chain
// EXPECT  from 005: no errors in chain
// 004 got its error cleared by previous P4ERRBIDIR (clear on read), last node (005) flags ok

// again send tele to 004 with error in CRC - node 002 forwards but also goes into CRC error
// sending P4ERRBIDIR(003) not 001
p4errbidir from 004: has error 48/sleep-tv-Clou
// EXPECT  from 004: has error 48/sleep-tv-Clou
// 002 and 004 are in CRC error but P4ERR starts at 003

// no new action
// sending P4ERRBIDIR(003) not 001
p4errbidir from 005: no errors in chain
// EXPECT  from 005: no errors in chain
// 002 is skipped 004 got its error cleared by previous P4ERRBIDIR (clear on read), last node (005) flags ok

// no new action
p4errbidir from 002: has error 48/sleep-tv-Clou
// EXPECT  from 002: has error 48/sleep-tv-Clou
// 002 was still in error

// no new action
p4errbidir from 005: no errors in chain
// EXPECT  from 005: no errors in chain
// 002 and 004 both cleared, last node (005) flags ok

// no new action
p4errloop  from 005: no errors in chain
// EXPECT  from 005: no errors in chain
// once chain is init, the direction request 'loop' of P4ERRLOOP is ignored, and direction of INITBIDIR is used

done
*/


// Simple `result` checking
#define CHECK() do { if(result!=0) Serial.printf("error %d/%s\n",result,aoresult_to_str(result)); } while(0)


// Some raw telegrams with CRC error
const uint8_t setmult_001_err[] = {0xA0, 0x05, 0x0D, 0x00, 0x00, 1+0xCE}; // setmult(0x001,0x0000) with crc err
const uint8_t setmult_002_err[] = {0xA0, 0x09, 0x0D, 0x00, 0x00, 1+0x7F}; // setmult(0x002,0x0000) with crc err
const uint8_t setmult_003_err[] = {0xA0, 0x0D, 0x0D, 0x00, 0x00, 1+0xF5}; // setmult(0x003,0x0000) with crc err
const uint8_t setmult_004_err[] = {0xA0, 0x11, 0x0D, 0x00, 0x00, 1+0x32}; // setmult(0x004,0x0000) with crc err
const uint8_t setmult_005_err[] = {0xA0, 0x15, 0x0D, 0x00, 0x00, 1+0xB8}; // setmult(0x005,0x0000) with crc err
const uint8_t setmult_00A_err[] = {0xA0, 0x29, 0x0D, 0x00, 0x00, 1+0x93}; // setmult(0x00A,0x0000) with crc err


void p4errbidir(int addr=0x001) {
  uint16_t raddr;
  uint8_t  temp;
  uint8_t  stat;
  aoresult_t result= aoosp_send_p4errbidir(addr, &raddr, &temp, &stat); 
  if( result!=aoresult_ok ) {
    Serial.printf("p4errbidir did not get response (error %d/%s)\n",result,aoresult_to_str(result) );
  } else if( stat & AOOSP_STAT_FLAGS_SAID_ERRORS ) {
    Serial.printf("p4errbidir from %03X: has error %02X/%s\n",raddr, stat,aoosp_prt_stat_said(stat) );
  } else {
    Serial.printf("p4errbidir from %03X: no errors in chain\n", raddr );
  }

  delay(3000);
  // CRC error is automatically cleared after readout; switch all nodes without error back on (active)
  result= aoosp_send_goactive(0x000); CHECK();
}


void p4errloop() {
  uint16_t raddr;
  uint8_t  temp;
  uint8_t  stat;
  aoresult_t result= aoosp_send_p4errloop(0x001, &raddr, &temp, &stat); CHECK();
  if( result!=aoresult_ok ) {
    Serial.printf("p4errloop did not get response (error %d/%s)\n",result,aoresult_to_str(result) );
  } else if( stat & AOOSP_STAT_FLAGS_SAID_ERRORS ) {
    Serial.printf("p4errloop  from %03X: has error %02X/%s\n",raddr, stat,aoosp_prt_stat_said(stat) );
  } else {
    Serial.printf("p4errloop  from %03X: no errors in chain\n", raddr );
  }

  delay(3000);
  // CRC error is automatically cleared after readout; switch all nodes without error back on (active)
  result= aoosp_send_goactive(0x000); CHECK();
}


void setup() {
  Serial.begin(115200);
  Serial.printf("\n\nWelcome to aoosp_p4err.ino\n");
  Serial.printf("version: result %s spi %s osp %s\n", AORESULT_VERSION, AOSPI_VERSION, AOOSP_VERSION );
  
  aospi_init();
  aoosp_init();
  Serial.printf("\n");

  aoresult_t result;
  uint16_t   last;
  uint8_t    temp;
  uint8_t    stat;
  Serial.printf("// chain is RESET\n");
  result= aoosp_send_reset(0x000); CHECK();

  Serial.printf("// dirmux set to loop\n");
  aospi_dirmux_set_loop();
  p4errloop();
  Serial.printf("// EXPECT  from 001: has error 10/unintialized-tV-clou\n");
  Serial.printf("// nodes come out of reset with 'overvoltage condition' flag set\n");
  Serial.printf("// first node sends error response over sio2 (=loop=forward)\n");
  Serial.printf("\n");

  Serial.printf("// dirmux set to bidir\n");
  aospi_dirmux_set_bidir();
  p4errbidir();
  Serial.printf("// EXPECT  from 001: has error 10/unintialized-tV-clou\n");
  Serial.printf("// nodes come out of reset with 'overvoltage condition' flag set\n");
  Serial.printf("// first node sends error response over sio1 (=bidir=backward)\n");
  Serial.printf("\n");

  Serial.printf("// chain is INITBIDIR, CLRERROR, GOACTIVE and SETPWMCHN(red)\n");
  result= aoosp_send_initbidir(0x001,&last,&temp,&stat); CHECK(); // bidir is default, see aospi_dirmux_set_loop();
  result= aoosp_send_clrerror(0x000); CHECK(); 
  result= aoosp_send_goactive(0x000); CHECK();
  result= aoosp_send_setpwmchn(0x000, 0/*chn*/, 0x3333/*red*/, 0x0000/*green*/, 0x0000/*blue*/); CHECK();
  result= aoosp_send_setpwmchn(0x000, 1/*chn*/, 0x3333/*red*/, 0x0000/*green*/, 0x0000/*blue*/); CHECK();
  result= aoosp_send_setpwmchn(0x000, 2/*chn*/, 0x3333/*red*/, 0x0000/*green*/, 0x0000/*blue*/); CHECK();
  p4errbidir();
  Serial.printf("// EXPECT  from 005: no errors in chain\n");
  Serial.printf("// no errors trigered yet, last node (005) flags ok\n");
  Serial.printf("\n");

  Serial.printf("// node 004 is SETUP for CRC checking but not yet trapping\n");
  result= aoosp_send_setsetup(0x004, AOOSP_SETUP_FLAGS_SAID_DFLT | AOOSP_SETUP_FLAGS_CRCEN ); CHECK(); 
  Serial.printf("// send tele to 004 with error in CRC\n");
  result = aospi_tx( setmult_004_err, sizeof setmult_004_err ); CHECK(); 
  p4errbidir();
  Serial.printf("// EXPECT  from 005: no errors in chain\n");
  Serial.printf("// trapping not enabled means P4ERR doesn't see error, last node (005) flags ok\n");
  Serial.printf("\n");

  Serial.printf("// node 004 is SETUP for CRC checking and trapping\n");
  result= aoosp_send_setsetup(0x004, AOOSP_SETUP_FLAGS_SAID_DFLT | AOOSP_SETUP_FLAGS_CRCEN | AOOSP_SETUP_FLAGS_CE ); CHECK(); 
  Serial.printf("// send tele to 004 with error in CRC\n");
  result = aospi_tx( setmult_004_err, sizeof setmult_004_err ); CHECK(); 
  p4errbidir();
  Serial.printf("// EXPECT  from 004: has error 48/sleep-tv-Clou\n");
  Serial.printf("// with trapping enabled node 004 responds with CRC error\n");
  Serial.printf("\n");

  Serial.printf("// node 002 is now also SETUP for CRC checking and trapping\n");
  result= aoosp_send_setsetup(0x002, AOOSP_SETUP_FLAGS_SAID_DFLT | AOOSP_SETUP_FLAGS_CRCEN | AOOSP_SETUP_FLAGS_CE ); CHECK(); 
  Serial.printf("// send tele to 004 with error in CRC - node 002 forwards but also goes into CRC error\n");
  result = aospi_tx( setmult_004_err, sizeof setmult_004_err ); CHECK(); 
  p4errbidir();
  Serial.printf("// EXPECT  from 002: has error 48/sleep-tv-Clou\n");
  Serial.printf("// 002 and 004 were in CRC error, but first one responds\n");
  Serial.printf("\n");

  Serial.printf("// no new action\n");
  p4errbidir();
  Serial.printf("// EXPECT  from 004: has error 48/sleep-tv-Clou\n");
  Serial.printf("// 002 got its error cleared by previous P4ERRBIDIR (clear on read), 004 responds\n");
  Serial.printf("\n");

  Serial.printf("// no new action\n");
  p4errbidir();
  Serial.printf("// EXPECT  from 005: no errors in chain\n");
  Serial.printf("// 004 got its error cleared by previous P4ERRBIDIR (clear on read), last node (005) flags ok\n");
  Serial.printf("\n");

  Serial.printf("// again send tele to 004 with error in CRC - node 002 forwards but also goes into CRC error\n");
  result = aospi_tx( setmult_004_err, sizeof setmult_004_err ); CHECK(); 
  Serial.printf("// sending P4ERRBIDIR(003) not 001\n");
  p4errbidir(3);
  Serial.printf("// EXPECT  from 004: has error 48/sleep-tv-Clou\n");
  Serial.printf("// 002 and 004 were in CRC error but P4ERR starts at 003\n");
  Serial.printf("\n");

  Serial.printf("// no new action\n");
  Serial.printf("// sending P4ERRBIDIR(003) not 001\n");
  p4errbidir(3);
  Serial.printf("// EXPECT  from 005: no errors in chain\n");
  Serial.printf("// 002 is skipped 004 got its error cleared by previous P4ERRBIDIR (clear on read), last node (005) flags ok\n");
  Serial.printf("\n");

  Serial.printf("// no new action\n");
  p4errbidir();
  Serial.printf("// EXPECT  from 002: has error 48/sleep-tv-Clou\n");
  Serial.printf("// 002 was still in error\n");
  Serial.printf("\n");

  Serial.printf("// no new action\n");
  p4errbidir();
  Serial.printf("// EXPECT  from 005: no errors in chain\n");
  Serial.printf("// 002 and 004 both cleared, last node (005) flags ok\n");
  Serial.printf("\n");

  Serial.printf("// no new action\n");
  p4errloop();
  Serial.printf("// EXPECT  from 005: no errors in chain\n");
  Serial.printf("// once chain is init, the direction request 'loop' of P4ERRLOOP is ignored, and direction of INITBIDIR is used\n");
  Serial.printf("\n");

  Serial.printf("done\n");
}


void loop() {
  delay(5000);
}

