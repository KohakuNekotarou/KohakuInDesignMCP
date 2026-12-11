/* kid_plugcfg.h - the C entry points of PluginConfig.txt's reading (rust/kid-plugcfg, in kohaku_idmcp.lib): what InDesign
   leaves out at the next start, and the folders it loads plug-ins from as well (KIDMCPPlugInManager, 2026-11-25). Nothing
   here writes the file.

   Texts are UTF-8; a list of paths is one text, one path a line. Each answer is a KidAnswer (kid.h): kid_ok, kid_text,
   kid_free. */

#ifndef KID_PLUGCFG_H
#define KID_PLUGCFG_H

#include "kid.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Text 0: every path under =Exclude, one a line, without its quotes. */
KidAnswer* kid_plugcfg_excluded(const uint8_t* text, size_t size);

/* Text 0: the folders under =Path, one a line. */
KidAnswer* kid_plugcfg_path_folders(const uint8_t* text, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* KID_PLUGCFG_H */
