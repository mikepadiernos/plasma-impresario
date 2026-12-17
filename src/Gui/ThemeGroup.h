/* Copyright (C) 2026 Plasma Impresario contributors
   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "Gui/SettingsGroups.h"
#include "UiUtils/FolderColors.h"
#include "UiUtils/Theme.h"
#include "UiUtils/ThemeProfiles.h"
#include "UiUtils/Workspaces.h"
#include <functional>

class KColorButton;
class KFontRequester;
class QFormLayout;
class QPlainTextEdit;

namespace Gui {

/** @short The appearance of Plasma Impresario: colours, effects, lines, lists,
text, profiles and the stylesheet

Every option follows Plasma until it is changed here, and nothing here changes
the desktop. Changes can be previewed in the window before they are saved;
cancelling or closing the dialog without saving goes back to the saved
appearance, including what Apply saved.
*/
class ThemeGroup : public SettingsGroupPage {
    Q_OBJECT
public:
    ThemeGroup(const SettingsContext &context, QWidget *parent);
    ~ThemeGroup() override;

    /** @short The options as the page shows them, validated */
    UiUtils::Theme::Values values() const;

    /** @short A short name of the appearance option stored as @arg entry, for lists of options */
    static QString optionLabel(const QString &entry);

    /** @short Follow the workspaces of the dialog's Workspaces group, which @arg workspaces gives, and hand a
    workspace changed here to @arg update, so that the group saves it; without them the page reads and saves the
    workspaces itself */
    void setWorkspaces(std::function<QList<UiUtils::Workspaces::Workspace>()> workspaces,
                       std::function<void(const UiUtils::Workspaces::Workspace &workspace)> update);

    /** @short Go back from a preview to the saved appearance */
    void discardChanges() override;

protected:
    void saveSettings() override;
    void showEvent(QShowEvent *event) override;

private:
    QWidget *colorsPage();
    QWidget *effectsPage();
    QWidget *listsPage();
    QWidget *textPage();
    QWidget *profilesPage();
    /** @short Say in the Profiles tab when the followed file is missing or cannot be read */
    void explainFollowedFile();
    QWidget *styleSheetPage();

    QComboBox *addChoice(QFormLayout *form, const QString &entry, const QString &label);
    QCheckBox *addFlag(QFormLayout *form, const QString &entry, const QString &text);
    QSpinBox *addNumber(QFormLayout *form, const QString &entry, const QString &label, const QString &suffix);
    KColorButton *addColor(QFormLayout *form, const QString &entry, const QString &label);
    void addFont(QFormLayout *form, const QString &entry, const QString &label);
    void watch(QWidget *editor);

    void showValues();
    void readWidgets();
    void onChanged();
    void updateDependent();
    void updateContrast();
    void preview();
    void resetToPlasma();

    void fillProfiles();
    void saveProfile();
    void useProfile();
    void deleteProfile();
    void importProfile();
    void exportProfile();
    void followTheme();
    void addProfile(UiUtils::ThemeProfiles::Profile profile);
    const UiUtils::ThemeProfiles::Profile *selectedProfile() const;

    void fillRules();
    void addRule();
    void removeRule();

    void checkStyleSheet();
    void importStyleSheet();
    void exportStyleSheet();

    const UiUtils::Workspaces::Workspace *activeWorkspace() const;
    /** @short The layers of the appearance with the options as the page shows them as the global ones */
    UiUtils::Theme::Layers layers() const;
    void addMarkers();
    void updateMarkers();
    /** @short Remove the value of @arg entry from the layer it comes from, so that the value below applies */
    void resetOption(const QString &entry);
    void changeWorkspace(const std::function<void(UiUtils::Workspaces::Workspace &)> &change);

    /** @short Which layer an option's value comes from, under its editor */
    struct Marker {
        QFormLayout *form = nullptr;
        QWidget *row = nullptr;
        QLabel *source = nullptr;
        QLabel *suspended = nullptr;
        QPushButton *reset = nullptr;
    };
    QHash<QString, Marker> m_markers;
    QList<UiUtils::Workspaces::Workspace> m_workspaces;
    std::function<QList<UiUtils::Workspaces::Workspace>()> m_workspaceSource;
    std::function<void(const UiUtils::Workspaces::Workspace &)> m_updateWorkspace;
    bool m_workspacesChanged = false;

    UiUtils::Theme::Values m_values;
    QList<UiUtils::ThemeProfiles::Profile> m_profiles;
    QList<UiUtils::FolderColors::Rule> m_rules;
    QString m_followed;
    QHash<QString, QWidget *> m_editors;
    QHash<QString, QCheckBox *> m_fontCustom;
    QHash<QString, std::pair<QCheckBox *, KColorButton *>> m_roles;
    QHash<QString, std::pair<QCheckBox *, KColorButton *>> m_accountColors;

    QComboBox *m_accentSource = nullptr;
    KColorButton *m_accent = nullptr;
    QLabel *m_contrast = nullptr;
    QComboBox *m_spacingPreset = nullptr;
    QCheckBox *m_livePreview = nullptr;
    QLabel *m_problems = nullptr;

    QListWidget *m_profileList = nullptr;
    QLineEdit *m_profileName = nullptr;
    QCheckBox *m_exportForOpus = nullptr;
    QCheckBox *m_exportStyleSheet = nullptr;
    QLineEdit *m_followedFile = nullptr;
    QLabel *m_profileStatus = nullptr;

    QListWidget *m_ruleList = nullptr;
    QComboBox *m_ruleAccount = nullptr;
    QComboBox *m_ruleMatch = nullptr;
    QLineEdit *m_rulePattern = nullptr;
    KColorButton *m_ruleColor = nullptr;
    QCheckBox *m_ruleSubfolders = nullptr;

    QLabel *m_styleSheetStatus = nullptr;

    bool m_loading = false;
    /** Whether the window shows a preview that is not saved */
    bool m_previewed = false;
};

} // namespace Gui
