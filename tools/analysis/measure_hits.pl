# Per WAV file: format, length, decay to -10/-20/-40 dB, pitch by zero crossings over time, spectrum peaks and band energy.
# usage: perl tools/analysis/measure_hits.pl <file.wav>...      (16-bit PCM)
use strict;
# usage: perl wav.pl file...   -> per file: format, length, decay, pitch track, spectrum peaks
for my $f (@ARGV){
  open my $h,'<:raw',$f or next; local $/; my $d=<$h>;
  if(substr($d,0,4) ne 'RIFF'){ print "$f: not a WAV (corrupt)\n\n"; next; }
  my($ch,$sr,$bits); my $p=12; my $raw;
  while($p+8<=length $d){ my $id=substr($d,$p,4); my $n=unpack('V',substr($d,$p+4,4));
    if($id eq 'fmt '){ ($ch,$sr)=unpack('x2 v V',substr($d,$p+8,8)); $bits=unpack('v',substr($d,$p+22,2)); }
    if($id eq 'data'){ $raw=substr($d,$p+8,$n); last; }
    $p+=8+$n+($n&1); }
  next unless $raw && $bits==16;
  my @v=unpack('s<*',$raw); my @s;
  for(my $i=0;$i+$ch<=@v;$i+=$ch){ my $a=0; $a+=$v[$i+$_] for 0..$ch-1; push @s,$a/$ch/32768; }
  my $n=@s; my $pk=0; my $pi=0; for my $i(0..$n-1){ if(abs($s[$i])>$pk){$pk=abs($s[$i]);$pi=$i} }
  # onset = first sample above 5% of peak
  my $on=0; for my $i(0..$n-1){ if(abs($s[$i])>0.05*$pk){$on=$i;last} }
  # RMS envelope in 2 ms hops
  my $hop=int($sr*0.002); my @env; for(my $i=$on;$i+$hop<$n;$i+=$hop){ my $e=0; $e+=$s[$_]**2 for $i..$i+$hop-1; push @env,sqrt($e/$hop); }
  my $emax=0; $emax=$_>$emax?$_:$emax for @env;
  my %t; for my $db(10,20,40){ my $th=$emax*10**(-$db/20); my $last=0; for my $k(0..$#env){ $last=$k if $env[$k]>$th } $t{$db}=($last+1)*2; }
  printf "%s: %dch %dHz %dbit, %.0f ms, peak %.2f, decay to -10/-20/-40 dB: %d/%d/%d ms\n",$f,$ch,$sr,$bits,$n/$sr*1000,$pk,$t{10},$t{20},$t{40};
  # pitch from zero crossings (positive-going) in successive windows
  my @zc; for my $i($on+1..$n-1){ push @zc,$i-1+(-$s[$i-1])/($s[$i]-$s[$i-1]) if $s[$i-1]<0 && $s[$i]>=0; }
  my @per; for my $k(1..$#zc){ push @per,[($zc[$k]-$on)/$sr*1000,$sr/($zc[$k]-$zc[$k-1])]; }
  my $line='  zero-cross Hz by time: ';
  for my $w([0,5],[5,10],[10,20],[20,40],[40,80],[80,160],[160,320]){ my @x=map{$_->[1]}grep{$_->[0]>=$w->[0]&&$_->[0]<$w->[1]}@per; next unless @x; @x=sort{$a<=>$b}@x; $line.=sprintf("%d-%dms:%.0f(n%d) ",@$w,$x[@x/2],scalar@x); }
  print "$line\n";
  # spectrum: Goertzel on first 100 ms (and 100-300 ms), log-spaced 40 Hz..18 kHz, list top peaks
  for my $seg([0,0.1],[0.1,0.3]){ my($a0,$b0)=map{$on+int($_*$sr)}@$seg; $b0=$n-1 if $b0>$n-1; next if $b0-$a0<$sr*0.03;
    my @res; my $N=$b0-$a0;
    for(my $fq=40;$fq<18000;$fq*=1.0293){ my $w=2*3.14159265*$fq/$sr; my $c=2*cos($w); my($q1,$q2)=(0,0);
      for my $i($a0..$b0-1){ my $win=0.5-0.5*cos(2*3.14159265*($i-$a0)/$N); my $q0=$s[$i]*$win+$c*$q1-$q2; $q2=$q1;$q1=$q0; }
      push @res,[$fq,sqrt($q1*$q1+$q2*$q2-$c*$q1*$q2)/$N]; }
    my $mx=0; $mx=$_->[1]>$mx?$_->[1]:$mx for @res; my @pk;
    for my $k(1..$#res-1){ push @pk,$res[$k] if $res[$k][1]>$res[$k-1][1] && $res[$k][1]>=$res[$k+1][1] && $res[$k][1]>$mx*0.25; }
    @pk=sort{$b->[1]<=>$a->[1]}@pk; @pk=@pk[0..9] if @pk>10; @pk=sort{$a->[0]<=>$b->[0]}@pk;
    # band energies
    my %be; for my $r(@res){ my $bn=$r->[0]<200?'<200':$r->[0]<1000?'200-1k':$r->[0]<4000?'1-4k':$r->[0]<9000?'4-9k':'9-18k'; $be{$bn}+=$r->[1]**2*$r->[0]; }
    my $tot=0; $tot+=$_ for values %be;
    printf "  spectrum %d-%d ms peaks (Hz:rel dB): %s\n",$seg->[0]*1000,$seg->[1]*1000,join(' ',map{sprintf('%.0f:%.0f',$_->[0],20*log($_->[1]/$mx)/log(10))}@pk);
    printf "    band energy %%: %s\n",join(' ',map{sprintf('%s=%.0f',$_,100*($be{$_}||0)/$tot)}('<200','200-1k','1-4k','4-9k','9-18k'));
  }
  print "\n";
}
