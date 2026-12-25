Add-Type -AssemblyName System.Drawing
$sizes=16,24,32,48,64,128,256
$ico=[IO.BinaryWriter]::new([IO.File]::Create("$PSScriptRoot\ThaiCube.ico"))
$ico.Write([int]65536)
$ico.Write([uint16]$sizes.Count)
$pos=6+16*$sizes.Count
$frames=foreach($n in $sizes){
    $bmp=[Drawing.Bitmap]::new($n,$n)
    $g=[Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode='AntiAlias'
    $g.ScaleTransform(($n/256),($n/256))
    function Fill-Face($color,$coords){
        $points=for($i=0;$i -lt $coords.Count;$i+=2){[Drawing.PointF]::new($coords[$i],$coords[$i+1])}
        $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$color"))
        $g.FillPolygon($brush,[Drawing.PointF[]]$points)
        $brush.Dispose()
    }
    Fill-Face '121B39' (128,2,244,59,244,196,128,254,12,196,12,59)
    Fill-Face 'FF6263' (128,12,235,65,128,119,21,65)
    Fill-Face 'FF9691' (21,65,128,12,235,65,128,22)
    $ys=65,85,105,145,165,188
    $left='EC304A','FFFFFF','2C428C','FFFFFF','EC304A'
    $right='BA163A','CFDDF7','172860','CFDDF7','BA163A'
    for($i=4;$i -ge 0;$i--){
        $a=$ys[$i];$b=$ys[$i+1]+1
        Fill-Face $left[$i] (21,$a,128,($a+54),128,($b+54),21,$b)
        Fill-Face $right[$i] (128,($a+54),235,$a,235,$b,128,($b+54))
    }
    $g.Dispose()
    $ms=[IO.MemoryStream]::new()
    $bmp.Save($ms,[Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    if($n -eq 256){[IO.File]::WriteAllBytes("$PSScriptRoot\ThaiCube.png",$ms.ToArray())}
    $ico.Write([int](257*($n%256)))
    $ico.Write([uint16]1)
    $ico.Write([uint16]32)
    $ico.Write([int]$ms.Length)
    $ico.Write([int]$pos)
    $pos+=$ms.Length
    ,$ms.ToArray()
    $ms.Dispose()
}
foreach($frame in $frames){$ico.Write([byte[]]$frame)}
$ico.Dispose()
