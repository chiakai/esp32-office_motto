from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def configure():
    base = ROOT / 'lib/FreeType/include/freetype/config'
    (base / 'ftmodule.h').write_text('''/* Project configuration: TrueType only, grayscale rendering. */
FT_USE_MODULE( FT_Driver_ClassRec, tt_driver_class )
FT_USE_MODULE( FT_Module_Class, sfnt_module_class )
FT_USE_MODULE( FT_Module_Class, psnames_module_class )
FT_USE_MODULE( FT_Renderer_Class, ft_smooth_renderer_class )
''', encoding='utf-8')
    path = base / 'ftoption.h'
    text = path.read_text(encoding='utf-8')
    for option in ['FT_CONFIG_OPTION_USE_LZW', 'FT_CONFIG_OPTION_USE_ZLIB']:
        text = text.replace('\n#define ' + option + '\n', '\n/* Project: disabled ' + option + ' */\n')
    path.write_text(text, encoding='utf-8')
if __name__ == '__main__': configure()
