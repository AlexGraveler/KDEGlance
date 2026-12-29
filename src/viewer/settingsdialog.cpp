// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 KDEGlance contributors
#include "settingsdialog.h"

#include "l10n.h"
#include "settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QButtonGroup>
#include <QGroupBox>
#include <QRadioButton>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace KDEGlance
{

SettingsDialog::SettingsDialog(Settings *settings, QWidget *parent)
    : QDialog(parent)
    , m_settings(settings)
    , m_shortcut(new QKeySequenceEdit(this))
    , m_sync(new QCheckBox(tr_("Select the previewed file in Dolphin"), this))
    , m_focusClose(new QCheckBox(tr_("Close the preview when it loses focus"), this))
    , m_prestart(new QCheckBox(tr_("Start KDEGlance in the background together with Dolphin (faster first preview)"), this))
    , m_hwdec(new QCheckBox(tr_("Use hardware video decoding when available (applies after restart)"), this))
    , m_rawEmbedded(new QCheckBox(tr_("Show the camera's embedded preview of RAW photos first (much faster)"), this))
    , m_sizes(new QLabel(this))
{
    setWindowTitle(tr_("KDEGlance Settings"));
    setWindowIcon(QIcon::fromTheme(u"org.kde.kdeglance"_s, QIcon::fromTheme(u"document-preview"_s)));

    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    auto *shortcutRow = new QHBoxLayout;
    m_shortcut->setMaximumSequenceLength(1);
    shortcutRow->addWidget(m_shortcut, 1);
    auto *defaultKey = new QToolButton(this);
    defaultKey->setText(tr_("Default (Space)"));
    shortcutRow->addWidget(defaultKey);
    form->addRow(tr_("Quick Look key in Dolphin:"), shortcutRow);
    m_previousFile=new QKeySequenceEdit(m_settings->previousFileKey(),this);
    m_previousFile->setObjectName(u"previousFileKey"_s);m_previousFile->setMaximumSequenceLength(1);
    m_nextFile=new QKeySequenceEdit(m_settings->nextFileKey(),this);
    m_nextFile->setObjectName(u"nextFileKey"_s);m_nextFile->setMaximumSequenceLength(1);
    form->addRow(tr_("Previous file:"),m_previousFile);form->addRow(tr_("Next file:"),m_nextFile);
    m_navigationError=new QLabel(this);m_navigationError->setObjectName(u"navigationError"_s);m_navigationError->setWordWrap(true);m_navigationError->setStyleSheet(u"color:#b33030"_s);form->addRow(m_navigationError);
    m_audioPolicy=new QComboBox(this);m_videoPolicy=new QComboBox(this);
    m_audioPolicy->setObjectName(u"audioPlaybackPolicy"_s);m_videoPolicy->setObjectName(u"videoPlaybackPolicy"_s);
    for(auto *combo:{m_audioPolicy,m_videoPolicy}) {
        combo->addItems({tr_("Remember Play/Pause"),tr_("Always play"),tr_("Always open paused")});
        connect(combo,qOverload<int>(&QComboBox::currentIndexChanged),this,&SettingsDialog::commit);
    }
    form->addRow(tr_("Audio playback:"),m_audioPolicy);form->addRow(tr_("Video playback:"),m_videoPolicy);
    connect(m_previousFile,&QKeySequenceEdit::editingFinished,this,&SettingsDialog::commit);
    connect(m_nextFile,&QKeySequenceEdit::editingFinished,this,&SettingsDialog::commit);
    layout->addLayout(form);

    for (QCheckBox *box : {m_sync, m_focusClose, m_prestart, m_hwdec, m_rawEmbedded}) {
        layout->addWidget(box);
        connect(box, &QCheckBox::toggled, this, &SettingsDialog::commit);
    }

    auto *filenameBox = new QGroupBox(tr_("Filename display"), this);
    auto *filenameLayout = new QHBoxLayout(filenameBox);
    m_filename = new QButtonGroup(this);
    const QStringList labels{tr_("Do not show"), tr_("Show at top"), tr_("Show at bottom")};
    for (int i = 0; i < labels.size(); ++i) {
        auto *radio = new QRadioButton(labels[i], filenameBox);
        m_filename->addButton(radio, i);
        filenameLayout->addWidget(radio);
    }
    connect(m_filename, &QButtonGroup::idClicked, this, &SettingsDialog::commit);
    layout->addWidget(filenameBox);
    m_syntax = new QCheckBox(tr_("Enable syntax highlighting in text files"), this);
    m_syntax->setObjectName(u"syntaxHighlighting"_s);
    connect(m_syntax, &QCheckBox::toggled, this, &SettingsDialog::commit);
    layout->addWidget(m_syntax);
    auto *syntaxHint = new QLabel(tr_("Syntax highlighting may slow down opening and viewing large files."), this);
    syntaxHint->setWordWrap(true);
    syntaxHint->setForegroundRole(QPalette::PlaceholderText);
    auto hintFont = syntaxHint->font(); hintFont.setItalic(true); syntaxHint->setFont(hintFont);
    layout->addWidget(syntaxHint);

    auto *sizesRow = new QHBoxLayout;
    sizesRow->addWidget(m_sizes, 1);
    auto *forget = new QPushButton(tr_("Forget window sizes"), this);
    sizesRow->addWidget(forget);
    layout->addLayout(sizesRow);

    auto *hint = new QLabel(tr_("Tip: a double middle click resets only this module’s remembered window size."), this);
    hint->setWordWrap(true);
    hint->setForegroundRole(QPalette::PlaceholderText);
    layout->addWidget(hint);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::RestoreDefaults | QDialogButtonBox::Close, this);
    layout->addWidget(buttons);

    connect(m_shortcut, &QKeySequenceEdit::editingFinished, this, &SettingsDialog::commit);
    connect(defaultKey, &QToolButton::clicked, this, [this] {
        m_shortcut->setKeySequence(QKeySequence(Qt::Key_Space));
        commit();
    });
    connect(forget, &QPushButton::clicked, this, [this] {
        m_settings->clearSavedSizes();
        load();
        Q_EMIT changed();
    });
    connect(buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [this] {
        m_settings->resetToDefaults();
        load();
        Q_EMIT changed();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    load();
}

SettingsDialog::~SettingsDialog()
{
    // QKeySequenceEdit emits editingFinished when it loses focus while the
    // dialog is being destroyed; this object must not be called back then.
    disconnect(m_shortcut, nullptr, this, nullptr);
    disconnect(m_previousFile,nullptr,this,nullptr);disconnect(m_nextFile,nullptr,this,nullptr);
    m_loading = true;
}

void SettingsDialog::load()
{
    m_loading = true;
    m_shortcut->setKeySequence(m_settings->shortcut());
    m_sync->setChecked(m_settings->syncSelection());
    m_focusClose->setChecked(m_settings->closeOnFocusLoss());
    m_prestart->setChecked(m_settings->prestartService());
    m_previousFile->setKeySequence(m_settings->previousFileKey());m_nextFile->setKeySequence(m_settings->nextFileKey());
    m_audioPolicy->setCurrentIndex(int(m_settings->playbackPolicy(SizeCategory::Audio)));
    m_videoPolicy->setCurrentIndex(int(m_settings->playbackPolicy(SizeCategory::Video)));
    m_hwdec->setChecked(m_settings->hardwareDecoding());
    m_rawEmbedded->setChecked(m_settings->rawPreferEmbeddedPreview());
    m_syntax->setChecked(m_settings->syntaxHighlighting());
    m_filename->button(int(m_settings->filenamePosition()))->setChecked(true);
    QStringList sizes;
    for (SizeCategory c : {SizeCategory::Image, SizeCategory::Video, SizeCategory::Audio, SizeCategory::Document, SizeCategory::Pdf, SizeCategory::Text, SizeCategory::Office}) {
        if (auto s = m_settings->savedSize(c)) {
            const QString name = c == SizeCategory::Image ? tr_("images") : c == SizeCategory::Video ? tr_("video") : c == SizeCategory::Audio ? tr_("audio") : c==SizeCategory::Pdf ? tr_("PDF") : c==SizeCategory::Text ? tr_("text") : c==SizeCategory::Office ? tr_("office documents") : tr_("documents");
            sizes << u"%1 %2×%3"_s.arg(name).arg(s->width()).arg(s->height());
        }
    }
    m_sizes->setText(sizes.isEmpty() ? tr_("Remembered window sizes: none") : tr_("Remembered window sizes: %1").arg(sizes.join(u", "_s)));
    m_loading = false;
}

void SettingsDialog::commit()
{
    if (m_loading) {
        return;
    }
    QKeySequence seq = m_shortcut->keySequence();
    if (seq.isEmpty()) {
        seq = QKeySequence(Qt::Key_Space);
    }
    if(seq==m_previousFile->keySequence() || seq==m_nextFile->keySequence()) {
        m_navigationError->setText(tr_("This key is assigned to file navigation"));return;
    }
    // Validate the complete key set before changing any live setting. An
    // invalid navigation edit must not leave Quick Look bound to an old
    // navigation key after only half of the form has been committed.
    Settings proposed=*m_settings;
    proposed.setShortcut(seq);
    const auto navigationError=proposed.setNavigationKeys(m_previousFile->keySequence(),m_nextFile->keySequence());
    m_navigationError->setText(navigationError);
    if(!navigationError.isEmpty())return;
    m_settings->setShortcut(seq);
    m_settings->setNavigationKeys(m_previousFile->keySequence(),m_nextFile->keySequence());
    m_settings->setSyncSelection(m_sync->isChecked());
    m_settings->setCloseOnFocusLoss(m_focusClose->isChecked());
    m_settings->setPrestartService(m_prestart->isChecked());
    m_settings->setPlaybackPolicy(SizeCategory::Audio,Settings::PlaybackPolicy(m_audioPolicy->currentIndex()));
    m_settings->setPlaybackPolicy(SizeCategory::Video,Settings::PlaybackPolicy(m_videoPolicy->currentIndex()));
    m_settings->setHardwareDecoding(m_hwdec->isChecked());
    m_settings->setRawPreferEmbeddedPreview(m_rawEmbedded->isChecked());
    m_settings->setSyntaxHighlighting(m_syntax->isChecked());
    m_settings->setFilenamePosition(Settings::FilenamePosition(m_filename->checkedId()));
    Q_EMIT changed();
}

} // namespace KDEGlance
