# CheckIt for Linux 0.4.4

An independent recreation of the look and feel of TouchStone's CheckIt 3.0, for old x86 Linux
machines (tested design target: ThinkPad 755C, 486DX4-75, Debian Woody, kernel 2.2).  It is a single
static 32-bit i386 binary with no library dependencies.  No TouchStone code or data is included.

## Install (as root, from wherever the tarball landed)

    cd /home/pkhoury && tar xzf checkit-linux-0.4.4.tar.gz && cd checkit-linux-0.4.4 && sh install.sh upgrade && checkit-linux --selftest

## Use

    checkit                      interactive screen (SysInfo / Benchmarks / Setup / Exit)
    checkit --info               hardware summary
    checkit --bench [--quick]    run the benchmarks and print results
    checkit --save 486SX-33      run the benchmarks and store them as a reference system
    checkit --baseline 486SX-33  choose which reference benchmarks compare against
    checkit --list               show reference systems (* = current baseline)
    checkit --conf FILE          use another config file
    checkit --mode cp437|utf8|dec   force the drawing mode
    checkit --detect             report the terminal type
    checkit --vbios              print text strings from the video BIOS ROM (root)
    checkit --vga-regs           dump VGA registers, read only (root)
    checkit --video              measure direct video speed (root)
    checkit --disk               measure disk transfer and seek times (root, read only)

In the Main System benchmark: `C` picks a reference system, `S` saves this run as a new
reference (and makes it the baseline), `R` runs again, `ESC` leaves.  Both write
`/usr/local/etc/checkit.conf`.

## Drawing modes

* Linux console: raw CP437 glyphs, identical to DOS (selected automatically).
* UTF-8 terminals: Unicode equivalents of the same characters.
* PuTTY/xterm without UTF-8: DEC line-drawing characters.  The half-block bar caps show as a
  checkerboard character in this mode.
  Set PuTTY to UTF-8 (Window > Translation) for the best look.

## Configuration: /usr/local/etc/checkit.conf

    dhry_scale = 0.5838
    whet_scale = 0.7468
    baseline = IBM PC-XT
    vid_scale = 1.0000
    disk_scale = 1.0000
    ref IBM PC-XT | 344 | 6.6 | 5000 | 85.0 | 87.0 | 21.0
    ref 486SX-33  | 12000 | 1900.0

Reference fields: Dhrystones, Whetstone K, direct video chars/s, disk K/s, average seek ms, track seek ms (`-` = none; trailing fields may be left out).
References are stored in DOS-CheckIt units.  The scale factors convert this program's raw
numbers into those units; compute them as `DOS result / raw Linux result` on a machine you have
measured both ways.  The shipped values come from a single machine and are provisional.

## Known limits

* Benchmark results are comparable between machines running this program.  They only approximate
  DOS CheckIt numbers, through the scale factors above.
* Video RAM size is read for Western Digital WD90C2x chips (such as the 755C WD90C24A); other chips show "Not detected".
* Video benchmark: direct text-mode writes to 0xB8000 via /dev/mem (root); the DOS BIOS-video test is not run.
  It saves and restores the screen memory it borrows.  `vid_scale` is uncalibrated (1.0) until compared with DOS.
* Disk benchmark: read-only reads of /dev/hda (then hdb..., sda...).  Seek times are estimated from timed 512-byte
  reads minus a same-area baseline, so they are approximate (a CompactFlash card reads as 0.1 ms, the floor).
  `disk_scale` is 1.0 until compared with DOS.
* Graph end-cap rule and the Entry/Intermediate/High thresholds are fitted to a few screenshots.
