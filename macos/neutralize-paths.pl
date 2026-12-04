#!/usr/bin/perl
# SPDX-FileCopyrightText: 2026 Jaume Ferrando
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Homebrew libraries (QCA, OpenSSL) have their plugin/module directories compiled in.
# Inside an app bundle, loading plugins from there would pull Homebrew's Qt/OpenSSL into
# the process. This replaces "/opt/homebrew" with "/nonexistent_" (same length) in such
# paths, both in 8-bit strings and in UTF-16 strings (QStringLiteral).
#
# usage: neutralize-paths.pl <file>...

use strict;
use warnings;

my $prefix = "/opt/homebrew";
my $replacement = "/nonexistent_";    # must have the same length

sub fix
{
	my ($s, $file) = @_;
	if ($s =~ m{^\Q$prefix\E/.*(?:/plugins|/ossl-modules|/engines-\d+)/?$})
	{
		print "    disabling compiled-in path $s in $file\n";
		return $replacement . substr($s, length($prefix));
	}
	return $s;
}

for my $file (@ARGV)
{
	open(my $in, '<:raw', $file) or die "cannot read $file: $!";
	my $data = do { local $/; <$in> };
	close($in);

	my $original = $data;
	(my $name = $file) =~ s{.*/}{};

	# 8-bit strings
	$data =~ s{([\x20-\x7e]{8,})}{fix($1, $name)}ge;

	# UTF-16LE strings
	$data =~ s{((?:[\x20-\x7e]\x00){8,})}{
		my $raw = $1;
		(my $s = $raw) =~ s/\x00//g;
		my $n = fix($s, $name);
		$n eq $s ? $raw : join('', map { $_ . "\x00" } split(//, $n));
	}ge;

	if ($data ne $original)
	{
		die "length mismatch in $file" if length($data) != length($original);
		open(my $out, '>:raw', $file) or die "cannot write $file: $!";
		print $out $data;
		close($out);
	}
}
