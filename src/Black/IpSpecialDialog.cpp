#include "IpSpecialDialog.h"

#include "ColourConstants.h" /* For White */

#define IP_SPECIAL_DIALOG_CONTROL_ID_YES  2000
#define IP_SPECIAL_DIALOG_CONTROL_ID_NO   2001
#define IP_SPECIAL_DIALOG_CONTROL_ID_EDIT 2002
#define IP_SPECIAL_DIALOG_CONTROL_ID_TEXT 2003

#define IP_SPECIAL_DIALOG_TEXT_SIZE    28
#define IP_SPECIAL_DIALOG_EDIT_MAX_LEN 100
#define IP_SPECIAL_DIALOG_YES_TEXT     "YES"
#define IP_SPECIAL_DIALOG_NO_TEXT      "NO"

IPSpecialDialog* IPSpecialDialog::Instance;

// BW1W120 005dd460 BW1M119 01107f20
IPSpecialDialog::IPSpecialDialog()
{
	field_0x14 = 0;
	field_0x18 = 0;
	field_0x1c = 0;
	field_0x20 = 0;
	JoinedRoom = false;
}

IPSpecialDialog::~IPSpecialDialog() {}

void IPSpecialDialog::Destroy()
{
	DialogBoxBase::Destroy();
}

// BW1W120 005dd4a0 BW1M119 01107cc0
void IPSpecialDialog::Init(uint32_t width, uint32_t height,
                           void(__stdcall* callback)(int, SetupBox*, SetupControl*, int, int))
{
	DialogBoxBase::Init(width, height, callback);
	field_0x20 = NEW(56) SetupStaticText(IP_SPECIAL_DIALOG_CONTROL_ID_TEXT, 50, 190, 650, 100, L"", TEXTJUSTIFY_CENTRE_BREAK);
	field_0x14 = NEW(57) SetupButton(IP_SPECIAL_DIALOG_CONTROL_ID_YES, 580, 350, 100, 50,
	                                 CHAR2WCHAR(IP_SPECIAL_DIALOG_YES_TEXT), 0);
	field_0x18 = NEW(58) SetupButton(IP_SPECIAL_DIALOG_CONTROL_ID_NO, 120, 350, 100, 50,
	                                 CHAR2WCHAR(IP_SPECIAL_DIALOG_NO_TEXT), 0);
	field_0x1c = NEW(59) SetupEdit(IP_SPECIAL_DIALOG_CONTROL_ID_EDIT, 100, 285, 580, 50, CHAR2WCHAR(" "), 1);
	field_0x1c->MaxLength = IP_SPECIAL_DIALOG_EDIT_MAX_LEN;
	field_0x20->text_size = IP_SPECIAL_DIALOG_TEXT_SIZE;
}

// BW1W120 005dd630 BW1M119 01107bd0
void IPSpecialDialog::InitControls()
{
	field_0x18->Hide(false);
	field_0x1c->MaxLength = IP_SPECIAL_DIALOG_EDIT_MAX_LEN;
	field_0x1c->label[0] = 0;
	field_0x1c->label[1] = 0;
	setup_box->SetFocusControl(field_0x1c);
}
