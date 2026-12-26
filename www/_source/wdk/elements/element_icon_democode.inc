$this->IncludeElement('icon');

$icon = new CIconElement($this->GetWebsite(), 'default');

$strOutput = '';
$strOutput .= $icon->RenderIcon('help');
$strOutput .= $icon->RenderIcon('mail');
$strOutput .= $icon->RenderIcon('link');
$strOutput .= $icon->RenderIcon('link-external');
$strOutput .= $icon->RenderIcon('list');
$strOutput .= $icon->RenderIcon('list-details');
$strOutput .= $icon->RenderIcon('back');
$strOutput .= $icon->RenderIcon('next');
$strOutput .= $icon->RenderIcon('search');
$strOutput .= $icon->RenderIcon('view');
$strOutput .= $icon->RenderIcon('modify');
$strOutput .= $icon->RenderIcon('duplicate');
$strOutput .= $icon->RenderIcon('delete');
$strOutput .= $icon->RenderIcon('undo');
$strOutput .= $icon->RenderIcon('import');
$strOutput .= $icon->RenderIcon('export');
$strOutput .= $icon->RenderIcon('execute');

$strOutput .= '<br/>';

$iconspin = new CIconElement($this->GetWebsite(), 'spin');
$strOutput .= $iconspin->RenderIcon('spinner');
$strOutput .= $iconspin->RenderIcon('refresh');
$strOutput .= $iconspin->RenderIcon('circle-o-notch');

// Optional variants: solid/fas, regular/far, brands/fab.
$strOutput .= $icon->RenderIcon('star', 'regular');
$strOutput .= $icon->RenderIcon('github', 'brands');
// Omit the variant to preserve the v4 meaning of names that also exist in v5.
$strOutput .= $icon->RenderIcon('arrows-alt'); // v4 fullscreen: expand-arrows-alt
$strOutput .= $icon->RenderIcon('arrows-alt', 'solid'); // native v5 movement arrows
// Generic output items also accept: {ICON id="star" variant="regular"}
// Only select variants available for the icon in Font Awesome Free.
// New v5 brands require an explicit brands variant; explicit variants use native v5 names.
$strOutput .= $icon->RenderIcon('discord', 'brands');
