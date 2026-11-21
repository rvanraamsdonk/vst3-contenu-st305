# Extracts the page images of a PDF (JPEG as is, Flate as PNG). Used to read the manuals and DR-55 notes.
# usage: perl tools/analysis/pdf_images.pl <file.pdf> <output prefix>
use strict; use Compress::Zlib;
my ($pdf,$out)=@ARGV; local $/; open my $f,'<:raw',$pdf or die; my $d=<$f>; my $n=0;
while($d=~/(\d+) 0 obj\s*(<<.*?>>)\s*stream\r?\n/sg){
  my ($id,$dict)=($1,$2); my $pos=pos($d);
  next unless $dict=~/\/Subtype\s*\/Image/;
  my $len;
  if($dict=~m{/Length\s+(\d+)\s+0\s+R}){ my $r=$1; ($len)=$d=~m{(?<!\d)$r 0 obj\s*(\d+)}; }
  else { ($len)=$dict=~m{/Length\s+(\d+)}; }
  my $s=substr($d,$pos,$len);
  my ($w)=$dict=~/\/Width\s+(\d+)/; my ($h)=$dict=~/\/Height\s+(\d+)/; my ($bpc)=$dict=~/\/BitsPerComponent\s+(\d+)/;
  my ($cs)=$dict=~/\/ColorSpace\s*(\S+)/; $n++;
  print "obj $id ${w}x$h bpc=$bpc len=$len\n";
  if($dict=~/DCTDecode/){ open my $o,'>:raw',sprintf("%s-%02d.jpg",$out,$n); print $o $s; next; }
  my $raw=uncompress($s); next unless defined $raw;
  my $ch = ($cs=~/RGB/)?3:1; my $rb=int(($w*$ch*$bpc+7)/8);
  my $r=''; for my $y(0..$h-1){ $r.="\0".substr($raw,$y*$rb,$rb);} $raw=$r;
  my $ct=$ch==3?2:0;
  my $chunk=sub{my($t,$b)=@_; pack('N',length $b).$t.$b.pack('N',crc32($t.$b))};
  open my $o,'>:raw',sprintf("%s-%02d.png",$out,$n);
  print $o "\x89PNG\r\n\x1a\n",$chunk->('IHDR',pack('NNCCCCC',$w,$h,$bpc,$ct,0,0,0)),$chunk->('IDAT',compress($raw)),$chunk->('IEND','');
}
