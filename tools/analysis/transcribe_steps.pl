# Long recordings: fits the step clock per segment and prints which voices sound on each step (BD/LT/HT/SD by
# band energy, CH or long metal by high-frequency onsets). Reliable for BD, SD, hi-hat; toms are often confused.
# usage: perl tools/analysis/transcribe_steps.pl <file.wav> [steps to print]
use strict;
# Per segment of a long recording: fit the step grid and print which voices sound on each step.
my ($f,$maxsteps)=@ARGV; $maxsteps||=32;
open my $h,'<:raw',$f or die; my $hd; read $h,$hd,12; my($ch,$sr,$bits,$doff,$dlen);
my $p=12; while(read $h,my $c,8){ my($id,$n)=unpack('a4 V',$c);
  if($id eq 'fmt '){ read $h,my $d,$n; (undef,$ch,$sr)=unpack('v v V',$d); $bits=unpack('v',substr($d,14,2)); }
  elsif($id eq 'data'){ $doff=$p+8; $dlen=$n; last } else { seek $h,$n+($n&1),1 } $p+=8+$n+($n&1); }
my $bs=$bits/8; seek $h,$doff,0; my $raw; read $h,$raw,$dlen; my $n=int($dlen/($bs*$ch)); my @s;
for my $i(0..$n-1){ my $v=unpack('l<',substr($raw,$i*$bs*$ch,3)."\0"); $v-=16777216 if $v>=8388608; push @s,$v/8388608; }   # left channel
undef $raw;
my $hop=int($sr*0.002); my @env; for(my $i=0;$i+$hop<$n;$i+=$hop){ my $e=0; $e+=$s[$_]**2 for $i..$i+$hop-1; push @env,sqrt($e/$hop) }
my $mx=0; for(@env){ $mx=$_ if $_>$mx }
my @seg; my $st=-1; my $quiet=0; for my $i(0..$#env){ if($env[$i]>$mx/300){ $st=$i if $st<0; $quiet=0 } else { $quiet++; if($st>=0 && $quiet>300){ push @seg,[$st,$i-$quiet] if $i-$quiet-$st>500; $st=-1 } } }
my $PI=3.14159265;
sub goertzel { my($a,$len,$fq)=@_; my $c=2*cos(2*$PI*$fq/$sr); my($q1,$q2)=(0,0);
  for my $i(0..$len-1){ my $x=$a+$i; last if $x>=$n; my $w=0.5-0.5*cos(2*$PI*$i/$len); my $q0=$s[$x]*$w+$c*$q1-$q2; $q2=$q1;$q1=$q0 } sqrt(abs($q1*$q1+$q2*$q2-$c*$q1*$q2))/$len }
sub hf { my($a,$len)=@_; my $e=0; for my $i($a+1..$a+$len){ last if $i>=$n; next if $i<1; my $d=$s[$i]-$s[$i-1]; $e+=$d*$d } sqrt($e/$len) }
my $segno=0;
for my $sg(@seg){ $segno++; my($a,$b)=@$sg;
  my @on; my $last=-100; for my $i($a..$b){ my $prev=$i>=3?$env[$i-3]:0; if($env[$i]>$mx/25 && $env[$i]>2.5*$prev && $i-$last>20){ push @on,$i*$hop; $last=$i } }
  next if @on<4;
  # step period: search 100..180 ms for best fit of onsets to a grid starting at the first onset
  my($bestT,$bestE)=(0,1e9); for(my $T=0.100;$T<=0.180;$T+=0.0002){ my $e=0; for my $o(@on){ my $x=($o-$on[0])/$sr/$T; my $d=$x-int($x+0.5); $e+=$d*$d } if($e<$bestE){$bestE=$e;$bestT=$T} }
  my $T=$bestT; my $nst=int(($b*$hop-$on[0])/$sr/$T+0.5)+1;
  printf "\nsegment %d: start %.2f s, step %.1f ms (%.1f bpm), %d steps, fit error %.3f\n",$segno,$on[0]/$sr,$T*1000,15/$T,$nst,sqrt($bestE/@on);
  my @vf=(["BD",88],["LT",140],["HT",188],["SD",248]); my $win=int($sr*0.055); my(%amp,%pre,%bmax,@h0,@hpre,@h1); my $hmax=0;
  my $ns=$nst<$maxsteps?$nst:$maxsteps;
  for my $k(0..$ns-1){ my $t=$on[0]+int($k*$T*$sr)-int($sr*0.003);
    for my $v(@vf){ my $a1=goertzel($t,$win,$v->[1]); my $a0=goertzel($t-$win,$win,$v->[1]); $amp{$v->[0]}[$k]=$a1; $pre{$v->[0]}[$k]=$a0; $bmax{$v->[0]}=$a1 if $a1>($bmax{$v->[0]}||0); }
    $h0[$k]=hf($t+int($sr*0.003),int($sr*0.02)); $hpre[$k]=hf($t-int($sr*0.02),int($sr*0.018)); $h1[$k]=hf($t+int($sr*0.07),int($sr*0.04)); $hmax=$h0[$k] if $h0[$k]>$hmax; }
  my %row; my %freqs;
  for my $k(0..$ns-1){
    for my $v(@vf){ my $nm=$v->[0]; $row{$nm}[$k]="x" if $amp{$nm}[$k]>0.3*$bmax{$nm} && $amp{$nm}[$k]>1.4*$pre{$nm}[$k]; }
    if($h0[$k]>0.08*$hmax && $h0[$k]>1.5*$hpre[$k]){ my $r=$h1[$k]/$h0[$k]; $row{$r>0.4?"LONG":"CH"}[$k]="x"; } }
  for my $v('LONG','CH','SD','HT','LT','BD'){ my $line=''; for my $k(0..$ns-1){ $line.='|' if $k && $k%4==0; $line.=$row{$v}[$k]||'.' }
    my $fqs=''; if($freqs{$v}){ my @q=sort{$a<=>$b}@{$freqs{$v}}; $fqs=sprintf('  %d Hz',$q[@q/2]) } printf "  %-4s %s%s\n",$v,$line,$fqs }
}
