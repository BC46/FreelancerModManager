# sectmod.pl - Possibly replace "sectionreplace" with "sectionmodify".
# Jason Hood, 15 to 17 February, 2011.

# Analyses a Freelancer mod's "sectionreplace" methods to determine if they can
# be replaced with "sectionmodify".  The replacement occurs if every line in
# dest occurs in source and no key is used twice.

# Usage: perl sectmod.pl sectionreplace.xml >sectionmodify.xml

while (<>)
{
  s/\s+\n$/\n/;
  if ($found_source)
  {
    $source_str .= $_;
    if (/\<\/source/)
    {
      $found_source = $find_source = $found_dest = $find_dest = 0;
      $new_source_str = $source_str;
      if (scalar keys %dest_line != scalar keys %source_line)
      {
	$replace = 1;
      }
      else
      {
	foreach $line (keys %dest_line)
	{
	  if (!exists($source_line{$line}))
	  {
	    $replace = 1;
	    last;
	  }
	  $line =~ s/\\/\\\\/g;
	  $new_source_str =~ s/$line//;
	}
      }
      if (!$replace)
      {
	foreach $key (keys %dest)
	{
	  if (!exists($source{$key}))
	  {
	    $line = $key . " =\n";
	    # Don't have its position, put it at the top to make it easy to find.
	    $new_source_str =~ s/\<source\>\n/\<source\>\n$line/;
	  }
	  elsif ($source{$key} eq $dest{$key})
	  {
	    $line = $key . " = " . $source{$key} . "\n";
	    $line =~ s/\\/\\\\/g;
	    $new_source_str =~ s/$line//;
	  }
	}
      }
      if ($replace)
      {
	print $data_str, $dest_str, $source_str;
      }
      else
      {
	$data_str =~ s/sectionreplace/sectionmodify/;
	print $data_str, $new_source_str;
      }
    }
    else
    {
      ($key, $value) = /(.*) = (.*)/;
      if (exists($source{$key}))
      {
	$source_line{$_} = "";
      }
      else
      {
	$source{$key} = $value;
      }
    }
  }
  elsif ($find_source)
  {
    $source_str .= $_;
    if (/\<source/)
    {
      $found_source = 1;
    }
  }
  elsif ($found_dest)
  {
    $dest_str .= $_;
    if (/\<\/dest/)
    {
      $source_str = "";
      $find_source = 1;
    }
    else
    {
      ($key, $value) = /(.*) = (.*)/;
      if (exists($dest{$key}))
      {
	$dest_line{$_} = "";
      }
      else
      {
	$dest{$key} = $value;
      }
    }
  }
  elsif ($find_dest)
  {
    if (/\<dest/)
    {
      $dest_str = $_;
      $found_dest = 1;
    }
    else
    {
      $data_str .= $_;
    }
  }
  elsif (/sectionreplace/)
  {
    $data_str = $_;
    $find_dest = 1;
    %dest = ();
    %source = ();
    %dest_line = ();
    %source_line = ();
    $replace = 0;
  }
  else
  {
    print;
  }
}
