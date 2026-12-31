// The splash screen of the graphical menu
#include "menu_gfx.h"
#if FRENS_GFX_MENU
#include "splash_picture.h"
#include "repo_code.h"

void splashPage(MenuGfx::Splash &page)
{
    static const MenuGfx::Credit credits[] = {
        {"Based on", "MAME, C. A. Lozano"},
        {nullptr, "P. Stroffolino, F. Priuli"},
        {nullptr, "A. A. Tang, R. Belmont"},
        {"6809, 6309", "Nathan Woods"},
        {"YM2151", "J. Burczynski, E. Corvi"},
        {"Pico port", "@frenskefrens"},
        {"HDMI driver", "fliperama86"},
        {"NES/WII controllers", "@PaintYourDragon"},
        {nullptr, "@adafruit"},
    };
    page.picture = &splashPicture;
    page.clip = &splashPictureClip;
    page.title = "Pico-Contra";
    page.subtitle = "Contra arcade emulator";
    page.credits = credits;
    page.creditCount = sizeof(credits) / sizeof(credits[0]);
    page.link = "github.com/PicoPlus-devel/pico-contra";
    page.repo = &repoCode;
}
#endif
