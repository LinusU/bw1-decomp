// Native definitions of the option widget constructors; upstream has not defined them yet.
#include <Black/SubOptionEntry.h>

SubOptionEntry::SubOptionEntry(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh,
                               bool32_t param_4, bool32_t param_5)
{
	SubMesh = sub_mesh;
	field_0x8 = param_4;
	field_0xc = param_5;
	SetCallback = set_callback;
	GetCallback = get_callback;
}

SubOptionEntryButton::SubOptionEntryButton(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
	field_0x18 = 0;
}

SubOptionEntryCheckBoxUnChecked::SubOptionEntryCheckBoxUnChecked(OptionCallback set_callback,
                                                                 OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
	field_0x18 = 0;
}

SubOptionEntryCheckBoxChecked::SubOptionEntryCheckBoxChecked(OptionCallback set_callback, OptionCallback get_callback,
                                                             uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
	field_0x18 = 0;
}

SubOptionEntrySlider::SubOptionEntrySlider(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh,
                                           uint8_t thumb_sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
	ThumbSubMesh = thumb_sub_mesh;
}

SubOptionEntryPicture::SubOptionEntryPicture(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 1, 1)
{
}

SubOptionEntryScroll::SubOptionEntryScroll(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
	field_0x1c = 0;
	field_0x18 = 0;
}

SubOptionEntryText::SubOptionEntryText(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
}

SubOptionEntryListBox::SubOptionEntryListBox(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
	field_0x18 = 0;
	field_0x1c = 0;
}

SubOptionEntryFrame::SubOptionEntryFrame(OptionCallback set_callback, OptionCallback get_callback, uint8_t sub_mesh)
	: SubOptionEntry(set_callback, get_callback, sub_mesh, 0, 1)
{
}
