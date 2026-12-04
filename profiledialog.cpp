#include "profiledialog.h"
#include "profilecommands.h"
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

ProfileDialog::ProfileDialog(ProgressStore &store, QWidget *parent)
    : QDialog(parent), store(store)
{
    setObjectName("profileDialog");
    setWindowTitle("Профиль игрока");
    setWindowModality(Qt::WindowModal);
    resize(620, 430);
    setMinimumWidth(520);
    setStyleSheet("QDialog, QLabel { background:#151922; color:#f6f7fb; }"
                  "QLineEdit { background:#252e40; color:white; border:2px solid #6f839f;"
                  " border-radius:8px; padding:10px; font-size:17px; }"
                  "QPushButton { background:#293142; color:white; border:2px solid #536078;"
                  " border-radius:8px; padding:8px 12px; font-size:15px; }"
                  "QPushButton:hover { border-color:#a9c5f2; }");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(12);
    player = new QLabel(this);
    player->setObjectName("profilePlayerName");
    player->setWordWrap(true);
    player->setStyleSheet("font-size:24px; font-weight:700;");
    layout->addWidget(player);
    summary = new QLabel(this);
    summary->setObjectName("profileProgress");
    summary->setWordWrap(true);
    summary->setStyleSheet("font-size:16px;");
    layout->addWidget(summary);
    auto *help = new QLabel("name Алексей — сохранить имя (можно с пробелами, до 24 символов).\n"
                           "profile — показать имя и сохранённый прогресс.\n"
                           "Смена имени сохраняет прогресс этого же игрока.", this);
    help->setWordWrap(true);
    layout->addWidget(help);
    auto *row = new QHBoxLayout;
    input = new QLineEdit(this);
    input->setObjectName("profileCommand");
    input->setAccessibleName("Команда профиля");
    input->setMaxLength(256);
    input->setPlaceholderText("Например: name Алексей");
    auto *run = new QPushButton("Выполнить", this);
    run->setObjectName("profileExecute");
    run->setAutoDefault(false);
    connect(run, &QPushButton::clicked, this, &ProfileDialog::execute);
    connect(input, &QLineEdit::returnPressed, this, &ProfileDialog::execute);
    row->addWidget(input, 1);
    row->addWidget(run);
    layout->addLayout(row);
    feedback = new QLabel(this);
    feedback->setObjectName("profileFeedback");
    feedback->setWordWrap(true);
    feedback->setMinimumHeight(52);
    feedback->setStyleSheet("color:#f4d18c;");
    layout->addWidget(feedback);
    auto *reload = new QPushButton("Повторить загрузку", this);
    reload->setObjectName("profileReload");
    reload->setAutoDefault(false);
    connect(reload, &QPushButton::clicked, this, [this] {
        QString error;
        const bool ok = this->store.load(&error);
        feedback->setText(ok ? "Профиль загружен из файла." : error);
        refresh();
        emit profileChanged();
    });
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setText("Закрыть");
    buttons->button(QDialogButtonBox::Close)->setAutoDefault(false);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto *bottom = new QHBoxLayout;
    bottom->addWidget(reload);
    bottom->addStretch();
    bottom->addWidget(buttons);
    layout->addLayout(bottom);
    refresh();
    if (!store.isWritable()) feedback->setText("Файл профиля не загружен. Исходные данные не перезаписываются. Исправь файл и повтори загрузку.");
    input->setFocus();
}

void ProfileDialog::refresh()
{
    player->setText("Игрок: " + store.playerName());
    QStringList lines;
    const QStringList names{"Простой", "Средний", "Сложный"};
    for (int i = 0; i < names.size(); ++i)
        lines << names[i] + (store.isComplete(i + 1) ? ": решена хотя бы одна задача" : ": пока нет решений");
    summary->setText(lines.join('\n'));
}

void ProfileDialog::execute()
{
    const ProfileCommand command = ProfileCommands::parse(input->text());
    if (command.type == ProfileCommand::Type::Invalid) {
        feedback->setText(command.error);
        return;
    }
    if (command.type == ProfileCommand::Type::SetName) {
        QString error;
        if (!store.setPlayerName(command.name, &error)) { feedback->setText(error); return; }
        feedback->setText("Имя сохранено. Оно восстановится при следующем запуске.");
        emit profileChanged();
    } else feedback->setText("Показан текущий профиль. Команда profile не изменяет данные.");
    refresh();
}
