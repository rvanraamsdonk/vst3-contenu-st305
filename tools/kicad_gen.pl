#!/usr/bin/perl
# Writes hardware/kicad/stixmaster.kicad_sch (KiCad 7 format) from the circuit description below.
# Run from the repo root:  perl tools/kicad_gen.pl
# Coordinates are in grid units of 2.54 mm. Values starting with "~" are fitted estimates, see docs/technical.md.
use strict; use warnings;

my $G = 2.54; my $uid = 0; my (@body, %refn);
my $ROOT = uuid();
sub uuid { $uid++; sprintf('5a305000-0000-4000-8000-%012x', $uid) }
sub mm { my $v = sprintf('%.2f', $_[0] * $G); $v =~ s/\.?0+$// if $v =~ /\./; $v }
sub fx { '(effects (font (size 1.27 1.27))' . ($_[0] // '') . ')' }

# ---------- symbol library (lib coordinates in mm, y up) ----------
my $ST = '(stroke (width 0.254) (type default))';
sub pl { my ($fill, @p) = @_; my $s = '(polyline (pts'; while (@p) { $s .= sprintf(' (xy %s %s)', shift @p, shift @p) } "$s) $ST (fill (type $fill)))" }
sub rect { "(rectangle (start $_[0] $_[1]) (end $_[2] $_[3]) $ST (fill (type " . ($_[4] // 'none') . ')))' }
sub circ { "(circle (center $_[0] $_[1]) (radius $_[2]) $ST (fill (type none)))" }
sub pin { my ($type, $x, $y, $ang, $len, $name, $num) = @_; "(pin $type line (at $x $y $ang) (length $len) (name \"$name\" " . fx() . ") (number \"$num\" " . fx() . '))' }
my %LIB;   # name => [ref prefix, graphics, pins, extra flags]
my ($p2, $p3) = (2 * $G, 3 * $G);
$LIB{RV}  = ['R', rect(-1.016, -2.54, 1.016, 2.54), pin('passive', 0, $p2, 270, 2.54, '~', 1) . pin('passive', 0, -$p2, 90, 2.54, '~', 2)];
$LIB{RH}  = ['R', rect(-2.54, -1.016, 2.54, 1.016), pin('passive', -$p2, 0, 0, 2.54, '~', 1) . pin('passive', $p2, 0, 180, 2.54, '~', 2)];
$LIB{CV}  = ['C', pl('none', -2.032, 0.508, 2.032, 0.508) . pl('none', -2.032, -0.508, 2.032, -0.508), pin('passive', 0, $p2, 270, 4.572, '~', 1) . pin('passive', 0, -$p2, 90, 4.572, '~', 2)];
$LIB{CH}  = ['C', pl('none', -0.508, -2.032, -0.508, 2.032) . pl('none', 0.508, -2.032, 0.508, 2.032), pin('passive', -$p2, 0, 0, 4.572, '~', 1) . pin('passive', $p2, 0, 180, 4.572, '~', 2)];
$LIB{LV}  = ['L', rect(-1.016, -2.54, 1.016, 2.54, 'outline'), pin('passive', 0, $p2, 270, 2.54, '~', 1) . pin('passive', 0, -$p2, 90, 2.54, '~', 2)];
$LIB{NPN} = ['Q', circ(1.27, 0, 2.8) . pl('none', 0, -1.905, 0, 1.905) . pl('none', 0, 0.635, 2.54, 2.54) . pl('none', 0, -0.635, 2.54, -2.54) . pl('outline', 2.54, -2.54, 1.27, -2.286, 2.032, -1.397, 2.54, -2.54),
             pin('input', -$p2, 0, 0, 5.08, 'B', 2) . pin('passive', 2.54, $p2, 270, 2.54, 'C', 1) . pin('passive', 2.54, -$p2, 90, 2.54, 'E', 3)];
$LIB{INV} = ['U', pl('none', -3.81, 3.81, -3.81, -3.81, 3.81, 0, -3.81, 3.81) . circ(4.445, 0, 0.635) . pl('none', -2.54, -1.016, -1.778, -1.016, -1.778, 1.016, -1.016, 1.016) . pl('none', -2.286, 1.016, -2.286, -1.016, -1.27, -1.016),
             pin('input', -$p3, 0, 0, 3.81, '~', 1) . pin('output', $p3, 0, 180, 2.54, '~', 2)];
$LIB{DH}  = ["D", pl("none", -1.27, 1.27, -1.27, -1.27, 1.27, 0, -1.27, 1.27) . pl("none", 1.27, 1.27, 1.27, -1.27), pin("passive", -$p2, 0, 0, 3.81, "A", 1) . pin("passive", $p2, 0, 180, 3.81, "K", 2)];
$LIB{PWRFLAG} = ['#FLG', pl('none', 0, 0, 0, 1.27, -1.016, 1.905, 0, 2.54, 1.016, 1.905, 0, 1.27), pin('power_out', 0, 0, 90, 0, 'pwr', 1), 'power'];
$LIB{GND} = ['#PWR', pl('none', 0, 0, 0, -1.27) . pl('none', -1.27, -1.27, 1.27, -1.27) . pl('none', -0.762, -1.905, 0.762, -1.905) . pl('none', -0.254, -2.54, 0.254, -2.54), pin('power_in', 0, 0, 270, 0, 'GND', 1), 'power'];
$LIB{'+6V'} = ['#PWR', pl('none', 0, 0, 0, 1.27) . pl('none', -0.762, 1.27, 0, 2.54, 0.762, 1.27, -0.762, 1.27), pin('power_in', 0, 0, 90, 0, '+6V', 1), 'power'];

sub libsyms {
  my $out = '';
  for my $n (sort keys %LIB) { my ($ref, $gfx, $pins, $pw, $names) = @{ $LIB{$n} };
    $out .= "(symbol \"sm:$n\"" . ($pw ? ' (power)' : '') . ' (pin_numbers hide) (pin_names (offset 0.508)' . ($names ? "" : " hide") . ') (in_bom yes) (on_board yes)'
         . " (property \"Reference\" \"$ref\" (at 0 0 0) " . fx() . ") (property \"Value\" \"$n\" (at 0 0 0) " . fx() . ')'
         . ' (property "Footprint" "" (at 0 0 0) ' . fx(' hide') . ') (property "Datasheet" "" (at 0 0 0) ' . fx(' hide') . ')'
         . " (symbol \"${n}_0_1\" $gfx) (symbol \"${n}_1_1\" $pins))\n"; }
  $out }

# ---------- placement helpers (grid units, y down) ----------
my ($OX, $OY) = (0, 0);
sub at { ($_[0] + $OX, $_[1] + $OY) }
sub place { my ($sym, $val, $x, $y, $npins, $rx, $ry) = @_; ($x, $y) = at($x, $y);
  my $pre = $LIB{$sym}[0]; my $ref = $pre . ++$refn{$pre}; my $pw = $LIB{$sym}[3];
  my ($X, $Y) = (mm($x), mm($y)); my $hide = $pw ? ' hide' : '';
  my $s = "(symbol (lib_id \"sm:$sym\") (at $X $Y 0) (unit 1) (in_bom yes) (on_board yes) (dnp no) (uuid " . uuid() . ')'
        . " (property \"Reference\" \"$ref\" (at " . mm($x + $rx) . ' ' . mm($y + $ry - 0.5) . ' 0) ' . fx(' (justify left)' . $hide) . ')'
        . " (property \"Value\" \"$val\" (at " . mm($x + $rx) . ' ' . mm($y + $ry + ($pw ? 0 : 0.5)) . ' 0) ' . fx($pw ? '' : ' (justify left)') . ')'
        . " (property \"Footprint\" \"\" (at $X $Y 0) " . fx(' hide') . ") (property \"Datasheet\" \"\" (at $X $Y 0) " . fx(' hide') . ')';
  $s .= " (pin \"$_\" (uuid " . uuid() . '))' for 1 .. $npins;
  $s .= " (instances (project \"stixmaster\" (path \"/$ROOT\" (reference \"$ref\") (unit 1)))))";
  push @body, $s; $ref }
sub RV  { place('RV', $_[0], $_[1], $_[2], 2, 0.8, 0) }
sub RH  { place('RH', $_[0], $_[1], $_[2], 2, -1.6, -1.3) }
sub CV  { place('CV', $_[0], $_[1], $_[2], 2, 1.2, 0) }
sub CH  { place('CH', $_[0], $_[1], $_[2], 2, -1.6, -1.8) }
sub LV  { place('LV', $_[0], $_[1], $_[2], 2, -4.6, 0) }
sub NPN { place('NPN', $_[0], $_[1], $_[2], 3, 2.4, 0) }
sub INV { place('INV', $_[0], $_[1], $_[2], 2, -1.2, -2.2) }
sub DH  { place("DH", $_[0], $_[1], $_[2], 2, -1.6, -1.8) }
# Box symbol with named pins. Pins are "NAME" or "NAME=NET": a net gets a stub and a global label, a bare pin a no-connect mark.
sub BOX { my ($type, $val, $x, $y, $w, $left, $right) = @_; my $n = @$left > @$right ? @$left : @$right; my $hw = $w / 2;
  if (!$LIB{$type}) { my ($pins, $k) = ("", 0);
    for my $i (0 .. $#$left)  { (my $nm = $left->[$i])  =~ s/=.*//; $pins .= pin("passive", -($hw + 2) * $G, -$i * $G, 0, 2 * $G, $nm, ++$k) }
    for my $i (0 .. $#$right) { (my $nm = $right->[$i]) =~ s/=.*//; $pins .= pin("passive", ($hw + 2) * $G, -$i * $G, 180, 2 * $G, $nm, ++$k) }
    $LIB{$type} = ["U", rect(-$hw * $G, 1.5 * $G, $hw * $G, -($n + 0.5) * $G), $pins, 0, 1]; }
  place($type, $val, $x, $y, @$left + @$right, -$hw, -3);
  for my $side ([$left, -($hw + 2), -2, "right"], [$right, $hw + 2, 2, "left"]) { my ($list, $px, $dx, $just) = @$side;
    for my $i (0 .. $#$list) { if ($list->[$i] =~ /=(.+)/) { my $net = $1; W($x + $px, $y + $i, $x + $px + $dx, $y + $i);
        if ($net eq "GND") { W($x + $px + $dx, $y + $i, $x + $px + $dx, $y + $i + 1) if 0; LBL("GND", $x + $px + $dx, $y + $i, $just) } else { LBL($net, $x + $px + $dx, $y + $i, $just) } }
      else { my ($nx, $ny) = at($x + $px, $y + $i); push @body, "(no_connect (at " . mm($nx) . " " . mm($ny) . ") (uuid " . uuid() . "))" } } } }
sub GND { place('GND', 'GND', $_[0], $_[1], 1, 0, 1.6) }
sub VCC { place('+6V', '+6V', $_[0], $_[1], 1, 0, -1.6) }
sub W { my @p = @_; while (@p >= 4) { my ($x1, $y1) = at($p[0], $p[1]); my ($x2, $y2) = at($p[2], $p[3]);
    push @body, '(wire (pts (xy ' . mm($x1) . ' ' . mm($y1) . ') (xy ' . mm($x2) . ' ' . mm($y2) . ')) (stroke (width 0) (type default)) (uuid ' . uuid() . '))'; splice(@p, 0, 2) } }
sub J { my @p = @_; while (@p) { my ($x, $y) = at(shift @p, shift @p); push @body, '(junction (at ' . mm($x) . ' ' . mm($y) . ') (diameter 0) (color 0 0 0 0) (uuid ' . uuid() . '))' } }
sub LBL { my ($name, $x, $y, $just) = @_; ($x, $y) = at($x, $y); push @body, "(global_label \"$name\" (shape passive) (at " . mm($x) . ' ' . mm($y) . ' ' . ($just eq 'right' ? 180 : 0) . ') ' . fx(" (justify $just)") . ' (uuid ' . uuid() . ')'
    . " (property \"Intersheetrefs\" \"\" (at 0 0 0) " . fx(' hide') . '))' }
sub TXT { my ($t, $x, $y, $size) = @_; ($x, $y) = at($x, $y); $size ||= 1.27; push @body, "(text \"$t\" (at " . mm($x) . ' ' . mm($y) . " 0) (effects (font (size $size $size)) (justify left bottom)) (uuid " . uuid() . '))' }

# ---------- circuit blocks ----------
# Bass drum: DR-55 BD (three-section phase-shift network around one transistor, plus buffer).
sub bass_drum { my ($c) = @_;
  TXT('BASS DRUM   topology: DR-55 BD (B)   capacitors fitted to 85 Hz (C)', -2, -8, 1.8);
  LBL('TRIG_BD', 8, -4, 'right'); W(8, -4, 12, -4); RH('680k', 14, -4); W(16, -4, 20, -4, 20, 10);
  W(4, 10, 6, 10); CH($c, 8, 10); W(10, 10, 14, 10); CH($c, 16, 10); W(18, 10, 22, 10); CH($c, 24, 10); W(26, 10, 28, 10);
  for my $x (4, 12, 20) { W($x, 10, $x, 12); RV('22k', $x, 14); GND($x, 16) }
  J(12, 10, 20, 10, 4, 10, 28, 10);
  NPN('2SC1815', 30, 10); RV('2.2M', 28, 6); W(28, 8, 28, 10);
  W(4, 10, 4, 4, 14, 4); CH($c, 16, 4); W(18, 4, 28, 4, 31, 4, 31, 8); J(28, 4, 31, 4);
  RV('10k', 31, 0); W(31, 2, 31, 4); VCC(31, -2);
  W(31, 12, 31, 14); RV('820', 31, 16); GND(31, 18); TXT('decay (trimmer on later DR-55)', 33, 19);
  W(31, 4, 34, 4, 34, 10, 36, 10); CH('47n', 38, 10); W(40, 10, 44, 10); NPN('2SC1815', 46, 10);
  RV('220k', 42, 6); W(42, 8, 42, 10); J(42, 10); W(42, 4, 47, 4, 47, 8); J(47, 4);
  RV('22k', 47, 0); W(47, 2, 47, 4); VCC(47, -2); W(47, 12, 47, 14); RV('1k', 47, 16); GND(47, 18);
  W(47, 4, 52, 4); RH('150k', 54, 4); W(56, 4, 58, 4); CH('27n', 60, 4); W(62, 4, 66, 4); LBL('BD_OUT', 66, 4, 'left');
}
# Tom / snare body: DR-55 SD cell (one-transistor bridged-T).
sub drum_cell { my ($name, $title, $c) = @_;
  TXT($title, 0, -3, 1.8);
  W(4, 8, 4, 6, 8, 6, 14, 6); RV('22k', 4, 10); GND(4, 12); J(8, 6);
  CH($c, 16, 6); W(18, 6, 21, 6, 25, 6, 25, 12); J(21, 6, 25, 6);
  W(8, 6, 8, 8); CV($c, 8, 10); W(8, 12, 8, 14, 12, 14, 14, 14); J(8, 14, 12, 14);
  CH($c, 16, 14); W(18, 14, 21, 14, 22, 14); J(21, 14); NPN('2SC1815', 24, 14);
  RV('2.2M', 21, 10); W(21, 6, 21, 8); W(21, 12, 21, 14);
  W(12, 14, 12, 16); RV('22k', 12, 18); GND(12, 20);
  W(8, 14, 8, 16); RV('470k', 8, 18); W(8, 20, 8, 22, 2, 22); LBL("TRIG_$name", 2, 22, 'right');
  RV('10k', 25, 2); VCC(25, 0); W(25, 4, 25, 6);
  W(25, 16, 25, 18); RV('330', 25, 20); GND(25, 22);
  W(25, 6, 30, 6); RH('180k', 32, 6); W(34, 6, 36, 6); CH('4.7n', 38, 6); W(40, 6, 44, 6); LBL("${name}_OUT", 44, 6, 'left');
}
# Six Schmitt-trigger oscillators summed into one line.
sub metal_source { my @c = @_;
  TXT('METAL SOURCE   TC4584BP, six oscillators (B)   frequencies fitted to the recorded lines (C)', -6, -8, 1.8);
  my $n = 0;
  for my $cv (@c) { my $y = 12 * $n++;
    INV('TC4584', 0, $y); RH('~100k', 0, $y - 4); W(-3, $y, -3, $y - 4, -2, $y - 4); W(2, $y - 4, 3, $y - 4, 3, $y); J(-3, $y, 3, $y);
    W(-3, $y, -3, $y + 1); CV($cv, -3, $y + 3); GND(-3, $y + 5);
    W(3, $y, 5, $y); CH('~1n', 7, $y); W(9, $y, 12, $y); J(12, $y) if $y > 0 && $n < @c; }
  W(12, 0, 12, 12 * (@c - 1)); W(12, 0, 16, 0); J(12, 0); LBL('METAL', 16, 0, 'left');
}
# Gated band-pass stage: DR-55 hi-hat (envelope transistor, tuned collector load).
sub metal_voice { my ($name, $title, $cenv, $ctank, $out) = @_; $out ||= "${name}_OUT";
  TXT($title, -16, -5, 1.8);
  LBL("TRIG_$name", -16, 2, 'right'); W(-16, 2, -14, 2); CH('47n', -12, 2); W(-10, 2, -9, 2, -8, 2); J(-9, 2);
  NPN('2SC1815', -6, 2); W(-9, 2, -9, 4); RV('1M', -9, 6); GND(-9, 8); W(-5, 0, -5, -2); VCC(-5, -2);
  W(-5, 4, -2, 4); RH('82k', 0, 4); W(2, 4, 6, 4, 14, 4, 14, 8); J(6, 4);
  W(6, 4, 6, 6); CV($cenv, 6, 8); GND(6, 10); TXT('envelope', 7.5, 11);
  LBL('METAL', 0, 16, 'right'); W(0, 16, 2, 16); CH('1n', 4, 16); W(6, 16, 8, 16); RH('10k', 10, 16); W(12, 16, 14, 16, 16, 16, 18, 16); J(14, 16, 16, 16);
  RV('2.2M', 14, 10); W(14, 12, 14, 16);
  NPN('2SC1815', 20, 16); W(16, 16, 16, 18); RV('1M', 16, 20); GND(16, 22); W(21, 18, 21, 20); GND(21, 20);
  W(21, 14, 21, 12, 21, 10); LV('45mH', 21, 8); W(21, 6, 21, 4); VCC(21, 4); J(21, 6, 21, 12);
  W(21, 6, 26, 6); CV($ctank, 26, 8); W(26, 10, 26, 12, 21, 12); J(26, 12);
  W(26, 12, 30, 12); RH('10k', 32, 12); W(34, 12, 36, 12); CH('2.2n', 38, 12); W(40, 12, 44, 12); LBL($out, 44, 12, 'left');
}

# Supply: 6 V from four cells or the adaptor.
sub supply {
  TXT('SUPPLY   6 V: four 1.5 V cells or AC adaptor (A)', 0, -5, 1.8);
  place('PWRFLAG', 'PWR_FLAG', 2, 0, 1, 0, -2.4); W(2, 0, 2, 2, 8, 2, 8, 0); VCC(8, 0);
  place('PWRFLAG', 'PWR_FLAG', 16, 0, 1, 0, -2.4); W(16, 0, 16, 2, 22, 2, 22, 4); GND(22, 4);
}
# Noise generator: DR-55 (two transistors, level trimmer).
sub noise_gen {
  TXT('NOISE   DR-55 noise generator (C)', 0, -5, 1.8);
  W(4, 0, 30, 0); RH('1k', 32, 0); W(34, 0, 36, 0, 36, -2); VCC(36, -2);
  W(26, 0, 26, 2); CV('22u', 26, 4); GND(26, 6); J(26, 0);
  W(4, 0, 4, 2); RV('10k', 4, 4); W(4, 6, 4, 8, 4, 10); NPN('2SC1815', 3, 12); W(4, 14, 4, 16); GND(4, 16);
  W(0, 8, 4, 8); J(4, 8); RV('2.2M', 0, 10); W(0, 12, 1, 12);
  W(4, 8, 7, 8); CH('2.2n', 9, 8); W(11, 8, 12, 8, 12, 12, 13, 12); J(12, 8);
  NPN('2SC1815', 15, 12); W(16, 14, 16, 16); GND(16, 16);
  W(12, 8, 12, 6); RH('2.2M', 14, 6); W(16, 6, 16, 8, 16, 10); J(16, 6, 16, 8);
  RV('10k trim', 16, 3); W(16, 5, 16, 6); W(16, 1, 16, 0); J(16, 0);
  W(16, 8, 22, 8); LBL('NOISE', 22, 8, 'left');
}
# Snare noise gate: DR-55 Q11.
sub snare_gate {
  TXT('SNARE NOISE GATE   DR-55 (C)   27n charged through 120k: rises in 3.2 ms, dies away over about 60 ms (fitted)', 0, -9, 1.8);
  LBL('TRIG_SD', 0, 4, 'right'); W(0, 4, 2, 4); DH('1S2473', 4, 4); W(6, 4, 8, 4); RH('120k', 10, 4); W(12, 4, 14, 4, 16, 4); J(14, 4);
  W(14, 4, 14, 6); CV('27n', 14, 8); GND(14, 10);
  RH('2.2M', 18, 4); W(20, 4, 22, 4, 24, 4); J(22, 4); NPN('2SC1815', 26, 4); W(27, 6, 27, 8); GND(27, 8);
  W(22, 4, 22, 6); RV('1M', 22, 8); GND(22, 10);
  LBL('NOISE', 10, -2, 'right'); W(10, -2, 12, -2); CH('2.2n', 14, -2); W(16, -2, 18, -2); RH('10k', 20, -2); W(22, -2, 22, 4);
  W(27, 2, 27, 0); RV('10k', 27, -4); W(27, -2, 27, 0); VCC(27, -6); J(27, 0);
  CV('5.6n', 31, -4); W(31, -2, 31, 0, 27, 0); W(31, -6, 27, -6); J(31, 0);
  W(31, 0, 34, 0); RH('10k', 36, 0); W(38, 0, 40, 0); CH('4.7n', 42, 0); W(44, 0, 48, 0); LBL('SD_OUT', 48, 0, 'left');
}
# Separate outputs, level sliders and mix: one row per output jack.
sub output_rows {
  TXT('SEPARATE OUTPUTS AND LEVEL SLIDERS (A: manual)   a plug in the jack opens NORM and removes the voice from the mix', 0, -5, 1.8);
  my $y = 0;
  for my $v (['BD', 'BD_OUT'], ['LT', 'LT_OUT'], ['HT', 'HT_OUT'], ['SD', 'SD_OUT'], ['HH', 'HH_OUT'], ['CY', 'CY_OUT']) {
    my ($n, $in) = @$v;
    BOX('JACK', "$n separate out", 8, $y, 8, ["IN=$in"], ["NORM=${n}_SL"]);
    BOX('SLIDER', "$n level", 34, $y, 8, ["TOP=${n}_SL", 'BOT=GND'], ["WIPER=${n}_W"]);
    LBL("${n}_W", 54, $y, 'right'); W(54, $y, 56, $y); RH('~47k', 58, $y); W(60, $y, 64, $y); LBL('MIX', 64, $y, 'left');
    $y += 6; }
  TXT('CH and OH share the HH jack and slider (A)', 0, $y);
}
# Accent, mix amplifier, tone, volume: parts known, wiring not traced.
sub output_stage {
  TXT('ACCENT, MIX, TONE, VOLUME   parts read from the board (A), wiring not traced: shown as blocks', 0, -5, 1.8);
  BOX('ACCENT', '2SK30A accent stage', 10, 0, 12, ['MIX=MIX', 'ACC=ACC', 'LEVEL=ACC_W'], ['OUT=MIX_ACC']);
  BOX('SLIDER', 'ACC level', 10, 8, 8, ['TOP=ACC', 'BOT=GND'], ['WIPER=ACC_W']);
  BOX('OPAMP', 'TA75558P 1/2: mix amplifier', 44, 0, 12, ['IN=MIX_ACC'], ['OUT=MIX_AMP']);
  BOX('TONE', 'TONE pot + 15n (153K): treble cut', 78, 0, 14, ['IN=MIX_AMP'], ['OUT=TONE_OUT']);
  BOX('OPAMP', 'TA75558P 2/2: output amplifier', 44, 8, 12, ['IN=TONE_OUT'], ['OUT=AMP_OUT']);
  BOX('VOLUME', 'VOL./POWER pot with switch', 78, 8, 14, ['IN=AMP_OUT', 'BOT=GND'], ['OUT=OUTPUT_JACK']);
  BOX('OUTJACK', 'OUT PUT jack', 112, 8, 10, ['TIP=OUTPUT_JACK', 'SLEEVE=GND'], []);
}
# Sequencer: DR-55 scheme with a second memory. Pin functions, not pin numbers.
sub sequencer {
  TXT('SEQUENCER   DR-55 scheme doubled (B)   pin functions shown; pin numbers and gate-level wiring not traced', 0, -6, 1.8);
  my @addr = ('A0=STEP0', 'A1=STEP1', 'A5=STEP2', 'A6=STEP3', 'A2=RHY0', 'A3=RHY1', 'A4=RHY2', 'A7=BAR_B', 'RW=WRITE', 'CE=RUN');
  BOX('TC5501P', 'TC5501P memory 1 (256 x 4)', 16, 0, 14, [@addr, 'DI1=WR_BD', 'DI2=WR_LT', 'DI3=WR_HT', 'DI4=WR_SD'], ['DO1=TRIG_BD', 'DO2=TRIG_LT', 'DO3=TRIG_HT', 'DO4=TRIG_SD']);
  BOX('TC5501P', 'TC5501P memory 2 (256 x 4)', 16, 20, 14, [@addr, 'DI1=WR_CH', 'DI2=WR_OH', 'DI3=WR_CY', 'DI4=WR_ACC'], ['DO1=TRIG_CH', 'DO2=TRIG_OH', 'DO3=TRIG_CY', 'DO4=ACC']);
  BOX('TC4520B', 'TC4520BP half B: step counter', 72, 0, 14, ['CLK=CLOCK', 'RESET=STEP_RST'], ['Q1=STEP0', 'Q2=STEP1', 'Q3=STEP2', 'Q4=STEP3']);
  BOX('TC4520A', 'TC4520BP half A: bar counter', 72, 8, 14, ['CLK=STEP_RST', 'RESET=STOPPED'], ['Q1=BAR0', 'Q2=BAR1', 'Q3=BAR2', 'Q4=BAR3']);
  BOX('STEPLEN', 'diode gate: reset at 16, or at 12 for rhythms 7 and 8', 72, 16, 14, ['Q3=STEP2', 'Q4=STEP3', 'SEL12=RHY_12'], ['RESET=STEP_RST']);
  BOX('RHYSEL', 'RHYTHM SELECTION switch + diode matrix', 72, 23, 14, [], ['A2=RHY0', 'A3=RHY1', 'A4=RHY2', 'SEL12=RHY_12']);
  BOX('VARSEL', 'VARIATION + FILL-IN switches, TC4584BP gates', 72, 31, 14, ['BAR0=BAR0', 'BAR1=BAR1', 'BAR2=BAR2', 'BAR3=BAR3'], ['A7=BAR_B']);
  TXT('A: BAR_B low.  B: high.  AB: BAR0.  FILL-IN 4 / 8 / 16: high when BAR0..1 / BAR0..2 / BAR0..3 are all high (last bar of the cycle).', 56, 38);
  BOX('CLOCK', 'TC4011UBP: tempo oscillator (TEMPO pot) + start/stop flip-flop', 72, 42, 14, ['START=KEY_START', 'STOP=KEY_STOP', 'TRIGIN=TRIG_IN'], ['CLOCK=CLOCK', 'RUN=RUN', 'STOPPED=STOPPED', 'TRIGOUT=TRIG_OUT']);
  BOX('WRITE', 'WRITE mode: keys step the counter; SOUND switch routes the note to one data input', 72, 50, 14, ['NOTE=KEY_START', 'REST=KEY_STOP', 'MODE=MODE_WRITE'], ['WRITE=WRITE', 'BD=WR_BD', 'LT=WR_LT', 'HT=WR_HT', 'SD=WR_SD', 'CH=WR_CH', 'OH=WR_OH', 'CY=WR_CY', 'ACC=WR_ACC']);
  BOX('PANEL', 'START, STOP keys, MODE switch, trigger jacks', 16, 40, 14, [], ['START=KEY_START', 'STOP=KEY_STOP', 'WRITE=MODE_WRITE', 'TRIGIN=TRIG_IN', 'TRIGOUT=TRIG_OUT']);
  BOX('LED', 'DOWN BEAT LED: lit on step 1', 16, 50, 14, ['S0=STEP0', 'S1=STEP1', 'S2=STEP2', 'S3=STEP3'], []);
  BOX('SQ', 'SQ jack: accent track', 16, 58, 14, ['IN=ACC'], []);
}

# ---------- sheet ----------
TXT('StixMaster SM305: reconstruction of the Sound Master Stix Programma ST-305. Sheet 1 area: sound generators', 10, 6, 2.5);
TXT('Values without a mark: Boss DR-55 service notes (Feb 21, 1980). Values with ~ : fitted to the sample recordings. See docs/technical.md for confidence per block.', 10, 9);
($OX, $OY) = (14, 26);  bass_drum('~47n');
($OX, $OY) = (104, 20); drum_cell('LT', 'LOW TOM   DR-55 SD cell (B)   138 Hz, trimmer 120 to 155 Hz (C)', '~15n');
($OX, $OY) = (104, 54); drum_cell('HT', 'HI TOM   DR-55 SD cell (B)   180 Hz, trimmer 165 to 195 Hz (C)', '~12n');
($OX, $OY) = (104, 88); drum_cell('SD', 'SNARE BODY   DR-55 SD cell (B)   247 Hz (C)   noise path: sheet 2', '~8.2n');
($OX, $OY) = (20, 66);  metal_source('~1.5n', '~1.5n', '~1.2n', '~1.2n', '~1n', '~1n');
($OX, $OY) = (176, 26); metal_voice('CH', 'CLOSED HI-HAT   DR-55 hi-hat stage (B)   tank 8.6 kHz, 46 ms (C)', '18n', '~7.5n', 'HH_OUT');
($OX, $OY) = (176, 62); metal_voice('OH', 'OPEN HI-HAT   same stage, long envelope   310 ms (C)', '~68n', '~7.5n', 'HH_OUT');
($OX, $OY) = (176, 98); metal_voice('CY', 'CYMBAL   second coil, tank 9.1 kHz Q 3.5, 544 ms to -20 dB (C)', '~220n', '~6.8n');

TXT('Sheet 2 area: supply, noise, snare gate, outputs, accent, mix, tone', 10, 140, 2.5);
($OX, $OY) = (14, 152);  noise_gen();
($OX, $OY) = (64, 158);  snare_gate();
($OX, $OY) = (130, 152); output_rows();
($OX, $OY) = (14, 204);  output_stage();
($OX, $OY) = (150, 204); supply();

TXT('Sheet 3 area: sequencer', 250, 14, 2.5);
($OX, $OY) = (254, 30);  sequencer();

my $out = "(kicad_sch (version 20230121) (generator eeschema)\n (uuid $ROOT)\n (paper \"A0\")\n"
  . ' (title_block (title "StixMaster SM305 - reconstruction") (rev "0.1") (company "Contenu") (comment 1 "Reconstruction: no factory schematic exists"))' . "\n"
  . " (lib_symbols\n" . libsyms() . " )\n " . join("\n ", @body) . "\n (sheet_instances (path \"/\" (page \"1\")))\n)\n";
my $dir = 'hardware/kicad'; mkdir 'hardware'; mkdir $dir;
open my $f, '>:raw', "$dir/stixmaster.kicad_sch" or die $!; print $f $out; close $f;
(my $lib = libsyms()) =~ s/"sm:/"/g;
open $f, '>:raw', "$dir/sm.kicad_sym" or die $!; print $f "(kicad_symbol_lib (version 20220914) (generator kicad_symbol_editor)\n$lib)\n"; close $f;
open $f, '>:raw', "$dir/sym-lib-table" or die $!; print $f "(sym_lib_table\n  (version 7)\n  (lib (name \"sm\")(type \"KiCad\")(uri \"\${KIPRJMOD}/sm.kicad_sym\")(options \"\")(descr \"StixMaster reconstruction symbols\"))\n)\n"; close $f;
open $f, '>:raw', "$dir/stixmaster.kicad_pro" or die $!; print $f "{\n  \"meta\": { \"filename\": \"stixmaster.kicad_pro\", \"version\": 1 }\n}\n"; close $f;
my ($o, $c) = (($out =~ tr/(//), ($out =~ tr/)//));
printf "wrote %s/stixmaster.kicad_sch: %d bytes, %d items, parens %d/%d %s\n", $dir, length $out, scalar @body, $o, $c, $o == $c ? 'balanced' : 'UNBALANCED';
