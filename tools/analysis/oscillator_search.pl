# Finds square-wave base frequencies whose odd harmonics land on the hi-hat lines measured in the recordings
# (docs/technical.md, calibration log), with no harmonic inside the band missing a line.
# usage: perl tools/analysis/oscillator_search.pl
use strict;
my @lines = (6225, 6855, 6930, 7005, 7155, 7335, 7785, 7995, 8100, 8175, 8295, 8565, 9150, 9330);
my @res;
for (my $f = 250; $f <= 1600; $f += 0.5)
{
    my ($hit, $miss) = (0, 0); my @m;
    for (my $k = 1; $k * $f < 9700; $k += 2)
    {
        my $h = $k * $f; next if $h < 6100 || $h > 9450;
        my $ok = 0; for my $l (@lines) { if (abs ($h - $l) <= 0.002 * $l) { $ok = $l; last } }
        if ($ok) { $hit++; push @m, $ok } else { $miss++ }
    }
    push @res, [$f, $hit, join (',', @m)] if $hit >= 2 && $miss == 0;
}
my %seen; my $n = 0;
for my $r (sort { $b->[1] <=> $a->[1] || $a->[0] <=> $b->[0] } @res) { next if $seen{$r->[2]}++; printf "%7.1f Hz  hits=%d  %s\n", @$r; last if ++$n >= 25 }
