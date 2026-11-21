// Renders the plugin editor to a PNG without a host.
// usage: ui_snapshot <out.png> [scene] [scale]   scenes: default, grid, settings, about
#include "../plugin/PluginEditor.h"
#include "contenu/ui/Theme.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String out = argc > 1 ? argv[1] : "ui.png";
    const juce::String scene = argc > 2 ? argv[2] : "default";
    const float scale = argc > 3 ? juce::String (argv[3]).getFloatValue() : 2.0f;

    StixMasterProcessor processor;
    processor.showGrid.store (scene == "grid");

    static contenu::brand::LookAndFeel look;
    std::unique_ptr<juce::Component> editor;
    if (scene == "about")
    {
        contenu::colours::applyTheme (true);
        editor = contenu::brand::createAboutPanel (stixMasterProduct(), [] {});
        editor->setLookAndFeel (&look);
    }
    else
        editor.reset (processor.createEditor());

    if (scene == "settings")
    {
        std::function<juce::Component* (juce::Component&)> find = [&find] (juce::Component& c) -> juce::Component*
        {
            if (c.getComponentID() == "settings") return &c;
            for (auto* child : c.getChildren()) if (auto* f = find (*child)) return f;
            return nullptr;
        };
        if (auto* sheet = find (*editor)) { sheet->setVisible (true); sheet->toFront (false); }
    }

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
    juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile (out);
    file.deleteFile();
    juce::FileOutputStream stream (file);
    juce::PNGImageFormat png;
    const bool ok = stream.openedOk() && png.writeImageToStream (image, stream);
    std::printf ("%s %s\n", ok ? "wrote" : "FAILED", file.getFullPathName().toRawUTF8());
    if (editor != nullptr) editor->setLookAndFeel (nullptr);
    return ok ? 0 : 1;
}
