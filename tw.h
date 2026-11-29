/*
 * $Id: tw.h,v 1.1 2005/03/12 18:37:42 rramirez Exp $
 */
#ifndef __TW_H__
#define __TW_H__

#define vchrTapWaveMin          0x1B00
#define vchrTapWaveMax          0x1BFF

#if !defined(vchrThumbWheelBack)
#define vchrThumbWheelBack		0x0131
#endif

#if !defined(vchrRockerUp)
#define vchrRockerUp            0x0132  // 5-way rocker up
#define vchrRockerDown          0x0133  // 5-way rocker down
#define vchrRockerLeft          0x0134  // 5-way rocker left
#define vchrRockerRight         0x0135  // 5-way rocker right
#define vchrRockerCenter        0x0136  // 5-way rocker center/press
#endif

/* Virtual character for TapWave input event. */
#define vchrTwInput             (vchrTapWaveMin + 0)

/* Virtual character for changing orientation and graffiti. */
#define vchrTwConfig            (vchrTapWaveMin + 1)

/* Virtual characters for special reserved buttons. */
#define vchrHome		vchrLaunch

/* Virtual characters for gaming buttons */
#define vchrFunction            vchrThumbWheelBack

/* Virtual characters for triggers. */
#define vchrTriggerLeft         (vchrTapWaveMin + 4)
#define vchrTriggerRight        (vchrTapWaveMin + 5)
#define vchrTriggerA            vchrTriggerLeft
#define vchrTriggerB            vchrTriggerRight

/* Map action buttons to Palm buttons for compatibility. */
#define vchrActionUp            (vchrTapWaveMin + 6)
#define vchrActionRight         (vchrTapWaveMin + 7)
#define vchrActionDown          (vchrTapWaveMin + 8)
#define vchrActionLeft          (vchrTapWaveMin + 9)

#define vchrActionA             vchrActionUp
#define vchrActionB             vchrActionRight
#define vchrActionC             vchrActionDown
#define vchrActionD             vchrActionLeft

/* Virtual characters for 5-way navigator. */
#define vchrNavUp               vchrRockerUp
#define vchrNavDown             vchrRockerDown
#define vchrNavLeft             vchrRockerLeft
#define vchrNavRight            vchrRockerRight
#define vchrNavSelect           vchrRockerCenter

#endif  /* __TW_H__ */
