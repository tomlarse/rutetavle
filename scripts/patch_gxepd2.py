"""
PlatformIO pre-build script: patch GxEPD2_3C.h to add nextPagePartial().

GxEPD2's tri-color class doesn't provide a way to write paged content to
DTM2 (register 0x13, the "previous" buffer) without triggering a display
refresh.  We need this to seed DTM2 after a tri-color refresh so that the
next BW differential (refresh_bw) has a correct comparison baseline.

This script inserts the nextPagePartial() method into GxEPD2_3C.h right
after the existing nextPageToPrevious() stub.
"""

Import("env")

import os


def patch_gxepd2(*args, **kwargs):
    # Find GxEPD2 in libdeps directory
    libdeps_dir = os.path.join(env["PROJECT_LIBDEPS_DIR"], env["PIOENV"])
    if not os.path.isdir(libdeps_dir):
        print("[patch_gxepd2] libdeps dir not found, skipping")
        return

    gxepd2_dir = None
    for d in os.listdir(libdeps_dir):
        if d.startswith("GxEPD2"):
            gxepd2_dir = os.path.join(libdeps_dir, d)
            break
    if not gxepd2_dir:
        print("[patch_gxepd2] GxEPD2 not found in libdeps, skipping")
        return

    header = os.path.join(gxepd2_dir, "src", "GxEPD2_3C.h")
    if not os.path.exists(header):
        print("[patch_gxepd2] GxEPD2_3C.h not found, skipping")
        return

    with open(header, "r") as f:
        content = f.read()

    if "nextPagePartial" in content:
        return  # already patched

    # The method to insert
    patch = '''
    // [PATCH] Single-pass write to DTM2 (0x13) for seeding the "previous" buffer.
    // Writes each page's _black_buffer to the "previous data" register only.
    // No display refresh is triggered - this is a data-only SPI transfer.
    bool nextPagePartial()
    {
      if (1 == _pages)
      {
        if (_using_partial_mode)
          epd2.writeImageToPrevious(_black_buffer, _pw_x, _pw_y, _pw_w, _pw_h);
        else
          epd2.writeImageToPrevious(_black_buffer, 0, 0, GxEPD2_Type::WIDTH, HEIGHT);
        return false;
      }
      uint16_t page_ys = _current_page * _page_height;
      if (_using_partial_mode)
      {
        uint16_t page_ye = _current_page < (_pages - 1) ? page_ys + _page_height : HEIGHT;
        uint16_t dest_ys = _pw_y + page_ys;
        uint16_t dest_ye = gx_uint16_min(_pw_y + _pw_h, _pw_y + page_ye);
        if (dest_ye > dest_ys)
        {
          epd2.writeImageToPrevious(_black_buffer, _pw_x, dest_ys, _pw_w, dest_ye - dest_ys);
        }
      }
      else
      {
        epd2.writeImageToPrevious(_black_buffer, 0, page_ys, GxEPD2_Type::WIDTH, gx_uint16_min(_page_height, HEIGHT - page_ys));
      }
      _current_page++;
      if (_current_page == _pages)
      {
        _current_page = 0;
        return false;
      }
      fillScreen(GxEPD_WHITE);
      return true;
    }
'''

    # Insert after nextPageToPrevious()
    anchor = "bool nextPageToPrevious() {return false;}; // no-op in this class"
    if anchor not in content:
        print("[patch_gxepd2] Could not find insertion point, skipping")
        return

    content = content.replace(anchor, anchor + "\n" + patch)

    with open(header, "w") as f:
        f.write(content)

    print("[patch_gxepd2] Patched GxEPD2_3C.h with nextPagePartial()")


# Run the patch immediately when the script loads (before compilation)
patch_gxepd2()
