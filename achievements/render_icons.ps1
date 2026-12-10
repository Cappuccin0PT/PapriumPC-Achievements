# SPDX-License-Identifier: GPL-3.0-or-later
# Render the editable vector recipes with Windows GDI+. No game artwork is read.
param([string]$AssetRootOverride='')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$assetRoot = Join-Path $PSScriptRoot 'icons'
if($AssetRootOverride){$assetRoot=$AssetRootOverride}
$recipes = Get-Content -LiteralPath (Join-Path $assetRoot 'render-recipes.json') -Raw | ConvertFrom-Json
function New-RoundPath([single]$x,[single]$y,[single]$w,[single]$h,[single]$radius) {
    $curve = [System.Drawing.Drawing2D.GraphicsPath]::new()
    $d = 2*$radius
    if ($d -gt 0) {
        $curve.AddArc($x,$y,$d,$d,180,90)
        $curve.AddArc(($x+$w-$d),$y,$d,$d,270,90)
        $curve.AddArc(($x+$w-$d),($y+$h-$d),$d,$d,0,90)
        $curve.AddArc($x,($y+$h-$d),$d,$d,90,90)
        $curve.CloseFigure()
    } else { $curve.AddRectangle([System.Drawing.RectangleF]::new($x,$y,$w,$h)) }
    return $curve
}
foreach ($recipe in $recipes) {
    foreach ($size in @(128,256)) {
        $folder = Join-Path $assetRoot ('png'+$size+'/'+$recipe.state)
        [void][System.IO.Directory]::CreateDirectory($folder)
        $bmp = [System.Drawing.Bitmap]::new($size,$size,[System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $g.Clear([System.Drawing.Color]::Transparent)
        $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
        $g.ScaleTransform(($size/128.0),($size/128.0))
        foreach ($cmd in $recipe.commands) {
            $brush=$null; $pen=$null; $curve=$null
            if ($cmd.fill -and $cmd.fill -ne 'none') { $brush=[System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml($cmd.fill)) }
            if ($cmd.stroke -and $cmd.stroke -ne 'none' -and $cmd.sw -gt 0) {
                $pen=[System.Drawing.Pen]::new([System.Drawing.ColorTranslator]::FromHtml($cmd.stroke),[single]$cmd.sw)
                $pen.LineJoin=[System.Drawing.Drawing2D.LineJoin]::Round
                $pen.StartCap=$pen.EndCap=[System.Drawing.Drawing2D.LineCap]::Round
            }
            switch ($cmd.kind) {
                'rect' {
                    $curve=New-RoundPath $cmd.x $cmd.y $cmd.w $cmd.h $cmd.r
                    if ($brush) {$g.FillPath($brush,$curve)}
                    if ($pen) {$g.DrawPath($pen,$curve)}
                }
                'circle' {
                    $box=[System.Drawing.RectangleF]::new(($cmd.x-$cmd.r),($cmd.y-$cmd.r),(2*$cmd.r),(2*$cmd.r))
                    if($brush){$g.FillEllipse($brush,$box)}
                    if($pen){$g.DrawEllipse($pen,$box)}
                }
                {$_ -in @('poly','line')} {
                    $pts=[System.Drawing.PointF[]]@($cmd.points | ForEach-Object {[System.Drawing.PointF]::new([single]$_[0],[single]$_[1])})
                    if($cmd.kind -eq 'poly') {
                        if($brush){$g.FillPolygon($brush,$pts)}
                        if($pen){$g.DrawPolygon($pen,$pts)}
                    } elseif($pen){$g.DrawLines($pen,$pts)}
                }
                'text' {
                    $font=[System.Drawing.Font]::new('Consolas',[single]$cmd.size,[System.Drawing.FontStyle]::Bold,[System.Drawing.GraphicsUnit]::Pixel)
                    $format=[System.Drawing.StringFormat]::new()
                    $format.Alignment=$format.LineAlignment=[System.Drawing.StringAlignment]::Center
                    $g.DrawString($cmd.text,$font,$brush,[System.Drawing.PointF]::new($cmd.x,$cmd.y),$format)
                    $font.Dispose();$format.Dispose()
                }
                'image' {
                    $sprite=[System.Drawing.Image]::FromFile((Join-Path $assetRoot $cmd.file))
                    $attributes=[System.Drawing.Imaging.ImageAttributes]::new()
                    if($cmd.grey){
                        $matrix=[System.Drawing.Imaging.ColorMatrix]::new()
                        $matrix.Matrix00=.18;$matrix.Matrix01=.18;$matrix.Matrix02=.18
                        $matrix.Matrix10=.36;$matrix.Matrix11=.36;$matrix.Matrix12=.36
                        $matrix.Matrix20=.06;$matrix.Matrix21=.06;$matrix.Matrix22=.06
                        $attributes.SetColorMatrix($matrix)
                    }
                    $g.InterpolationMode=[System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
                    $g.PixelOffsetMode=[System.Drawing.Drawing2D.PixelOffsetMode]::Half
                    $g.DrawImage($sprite,[System.Drawing.Rectangle]::new($cmd.x,$cmd.y,$cmd.w,$cmd.h),0,0,$sprite.Width,$sprite.Height,[System.Drawing.GraphicsUnit]::Pixel,$attributes)
                    $attributes.Dispose();$sprite.Dispose()
                    $g.PixelOffsetMode=[System.Drawing.Drawing2D.PixelOffsetMode]::Default
                }
            }
            if($brush){$brush.Dispose()};if($pen){$pen.Dispose()};if($curve){$curve.Dispose()}
        }
        $bmp.Save((Join-Path $folder ($recipe.id+'.png')),[System.Drawing.Imaging.ImageFormat]::Png)
        $g.Dispose();$bmp.Dispose()
    }
}
$unlocked=@($recipes | Where-Object state -eq 'unlocked')
$sheet=[System.Drawing.Bitmap]::new(1050,(64+172*[int][math]::Ceiling($unlocked.Count/7.0)))
$g=[System.Drawing.Graphics]::FromImage($sheet)
$g.Clear([System.Drawing.ColorTranslator]::FromHtml('#0B1220'))
$white=[System.Drawing.SolidBrush]::new([System.Drawing.ColorTranslator]::FromHtml('#EAF1FC'))
$titleFont=[System.Drawing.Font]::new('Segoe UI',18,[System.Drawing.FontStyle]::Bold)
$labelFont=[System.Drawing.Font]::new('Consolas',8,[System.Drawing.FontStyle]::Regular)
$g.DrawString('PAPRIUM / LOCAL ACHIEVEMENT ICONS',$titleFont,$white,18,12)
for($i=0;$i -lt $unlocked.Count;$i++){
    $x=11+($i%7)*150;$y=64+[math]::Floor($i/7)*172
    $img=[System.Drawing.Image]::FromFile((Join-Path $assetRoot ('png128/unlocked/'+$unlocked[$i].id+'.png')))
    $g.DrawImage($img,[int]$x,[int]$y,128,128);$img.Dispose()
    $g.DrawString($unlocked[$i].id,$labelFont,$white,[single]($x+2),[single]($y+134))
}
$sheet.Save((Join-Path $assetRoot 'PREVIEW_ICONS.png'),[System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose();$sheet.Dispose();$white.Dispose();$titleFont.Dispose();$labelFont.Dispose()
Write-Output ('Rendered '+$unlocked.Count+' badge icons in both sizes and states; preview saved.')
