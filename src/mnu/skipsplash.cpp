// Optional boot splash bypass linked outside the stock game sections.
#include "unk/001A6830.h"

#define SKIP_SPLASH_CODE __attribute__((section(".ror_skip_splash.text")))

static const int TitleRunning = 4;
static const int TitleSplashSubmenu = 0;
static const int FirstLogoDelay = 4;
static const int SplashEntry = 0;

class BedPad;

extern "C" int __real_func_001A92A0(MnuTitle *, const BedPad *);

extern "C" SKIP_SPLASH_CODE int __wrap_func_001A92A0(MnuTitle *title, const BedPad *pad)
{
    // Step 3 has closed the memory-card menu and set up the first logo delay.
    // The stock step 0 sees that the boot check already ran and prepares the
    // Press START sprites and title music path. No logo or movie is open yet.
    if (title->m_open == 1 && title->m_step0 == TitleRunning &&
        title->m_mode == TitleSplashSubmenu && title->m_subStep == FirstLogoDelay) {
        title->m_subStep = SplashEntry;
    }

    return __real_func_001A92A0(title, pad);
}
