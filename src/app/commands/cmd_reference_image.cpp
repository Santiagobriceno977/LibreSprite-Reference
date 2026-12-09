// LibreSprite - Licensed under the GNU GPL v2.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/commands/command.h"
#include "app/commands/params.h"
#include "app/file_selector.h"
#include "app/find_widget.h"
#include "app/load_widget.h"
#include "app/modules/editors.h"
#include "app/ui/editor/editor.h"
#include "she/surface.h"
#include "she/system.h"
#include "ui/entry.h"
#include "ui/slider.h"
#include "ui/window.h"

namespace app {

class ReferenceImageCommand : public Command {
public:
  ReferenceImageCommand() : Command("ReferenceImage", "Referencia HD", CmdUIOnlyFlag) {}
  Command* clone() const override { return new ReferenceImageCommand(*this); }

private:
  std::string m_action;

  void onLoadParams(const Params& params) override {
    m_action = params.has_param("action") ? params.get("action") : "load";
  }

  bool onEnabled(Context*) override {
    return current_editor && (m_action == "load" || current_editor->reference().image);
  }

  bool onChecked(Context*) override {
    return m_action == "toggle" && current_editor &&
      current_editor->reference().image && current_editor->reference().visible;
  }

  void onExecute(Context*) override {
    auto* editor = current_editor;
    if (!editor)
      return;
    auto& ref = editor->reference();
    if (m_action == "load") {
      auto path = show_file_selector("Cargar referencia HD", "", "png,jpg,jpeg", FileSelectorType::Open);
      if (path.empty())
        return;
      Editor::Reference next;
      next.image.reset(she::instance()->loadRgbaSurface(path.c_str()),
                       [](she::Surface* s) { if (s) s->dispose(); });
      if (!next.image)
        return;
      ref = next;
    }
    else if (m_action == "remove")
      ref = Editor::Reference();
    else if (m_action == "toggle")
      ref.visible = !ref.visible;
    else if (m_action == "fit") {
      ref.x = ref.y = 0;
      ref.scale = 100;
      ref.visible = true;
    }
    else if (m_action == "settings") {
      const auto previous = ref;
      std::unique_ptr<ui::Window> window(load_widget<ui::Window>("reference_image.xml", "reference_image"));
      auto* opacity = find_widget<ui::Slider>(window.get(), "opacity");
      auto* scale = find_widget<ui::Slider>(window.get(), "scale");
      auto* x = find_widget<ui::Entry>(window.get(), "x");
      auto* y = find_widget<ui::Entry>(window.get(), "y");
      auto* ok = find_widget<ui::Widget>(window.get(), "ok");
      opacity->setValue(ref.opacity);
      scale->setValue(ref.scale);
      x->setTextf("%d", ref.x);
      y->setTextf("%d", ref.y);
      auto preview = [=, &ref] {
        ref.opacity = opacity->getValue();
        ref.scale = scale->getValue();
        ref.x = x->textInt();
        ref.y = y->textInt();
        ref.visible = true;
        editor->invalidate();
      };
      opacity->Change.connect(preview);
      scale->Change.connect(preview);
      x->Change.connect(preview);
      y->Change.connect(preview);
      preview();
      window->openWindowInForeground();
      if (window->closer() != ok)
        ref = previous;
    }
    editor->invalidate();
  }
};

Command* CommandFactory::createReferenceImageCommand()
{
  return new ReferenceImageCommand;
}

} // namespace app
