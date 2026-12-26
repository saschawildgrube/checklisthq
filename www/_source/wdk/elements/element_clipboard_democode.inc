$this->IncludeElement('clipboard');

$clipboard = new CClipboardElement($this->GetWebsite(),'default');

// Copy a supplied value without binding to a form control.
$strValue = 'Example text with & < > "quotes" and {literal tokens}.';
$strOutput = '<p>'.$clipboard->RenderClipboardText('example text',$strValue).'</p>';

// Copy the current input value, including edits made after rendering.
$strInputID = 'clipboard-demo-'.uniqid();
$strOutput .= '<p><label for="'.$strInputID.'">Editable text</label> ';
$strOutput .= '<input type="text" id="'.$strInputID.'" value="Edit this text before copying"/>';
$strOutput .= ' '.$clipboard->RenderClipboardElementId('editable text',$strInputID).'</p>';

// Copy a masked password without revealing it or submitting a form.
$strPasswordID = 'clipboard-demo-password-'.uniqid();
$strOutput .= '<p><label for="'.$strPasswordID.'">Example password</label> ';
$strOutput .= '<input type="password" id="'.$strPasswordID.'" value="demo-password"/>';
$strOutput .= ' '.$clipboard->RenderClipboardElementId('example password',$strPasswordID).'</p>';