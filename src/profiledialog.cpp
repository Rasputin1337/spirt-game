#include "profiledialog.h"
#include "profilecommands.h"
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {
struct DifficultyStyle {
    const char *title;
    const char *accent;
};

const DifficultyStyle styles[3] = {
    {"Простой", "#67d8e6"},
    {"Средний", "#a9c5f2"},
    {"Сложный", "#eac477"},
};
}

QString ProfileDialog::formatTime(qint64 ms)
{
    return QString("%1:%2.%3").arg(ms / 60000)
        .arg(ms / 1000 % 60, 2, 10, QLatin1Char('0'))
        .arg(ms / 100 % 10);
}

QString ProfileDialog::bestTimeLine(const ProgressStore &store, int level)
{
    const QVector<ProfileRecord> records = store.records(level);
    if (records.isEmpty()) return "-";
    return formatTime(records.front().ms);
}

ProfileDialog::ProfileDialog(ProgressStore &store, QWidget *parent)
    : QDialog(parent), store(store)
{
    setObjectName("profileDialog");
    setWindowTitle("Профиль игрока");
    setWindowModality(Qt::WindowModal);
    resize(680, 620);
    setMinimumSize(560, 480);
    setStyleSheet("QDialog { background:#151922; }"
                  "QLabel { color:#f6f7fb; }"
                  "QLineEdit { background:#252e40; color:white; border:2px solid #6f839f;"
                  " border-radius:8px; padding:10px; font-size:17px; }"
                  "QLineEdit:focus { border-color:#a9c5f2; }"
                  "QPushButton { background:#293142; color:white; border:2px solid #536078;"
                  " border-radius:8px; padding:8px 14px; font-size:15px; }"
                  "QPushButton:hover { border-color:#a9c5f2; }"
                  "QScrollArea { border:none; background:transparent; }");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 18, 22, 18);
    layout->setSpacing(10);

    auto *header = new QHBoxLayout;
    player = new QLabel(this);
    player->setObjectName("profilePlayerName");
    player->setWordWrap(true);
    player->setStyleSheet("font-size:24px; font-weight:700;");
    header->addWidget(player, 1);
    layout->addLayout(header);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto *scrollContent = new QWidget(scroll);
    scrollContent->setStyleSheet("background:transparent;");
    auto *scrollLayout = new QVBoxLayout(scrollContent);
    scrollLayout->setContentsMargins(0, 4, 0, 4);
    summary = new QLabel(scrollContent);
    summary->setObjectName("profileProgress");
    summary->setWordWrap(true);
    summary->setTextFormat(Qt::RichText);
    scrollLayout->addWidget(summary);
    scrollLayout->addStretch();
    scroll->setWidget(scrollContent);
    layout->addWidget(scroll, 1);

    auto *hint = new QLabel("Команды: name Алексей — сохранить имя (до 24 символов), "
                            "profile — показать прогресс без изменений.", this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#8590a3; font-size:13px;");
    layout->addWidget(hint);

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
    feedback->setMinimumHeight(40);
    feedback->setStyleSheet("color:#f4d18c;");
    layout->addWidget(feedback);

    auto *reload = new QPushButton("Повторить загрузку", this);
    reload->setObjectName("profileReload");
    reload->setAutoDefault(false);
    reload->setStyleSheet("QPushButton { background:#1f2736; color:#d5dce9; }"
                          "QPushButton:hover { border-color:#67d8e6; color:white; }");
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
    QString html;
    for (int i = 0; i < 3; ++i) {
        const auto &style = styles[i];
        const QVector<ProfileRecord> records = store.records(i + 1);
        html += QString::fromUtf8("<p style=\"margin:10px 0 2px 0; font-size:19px;"
                                  " font-weight:700; color:%1;\">%2"
                                  " <span style=\"font-size:14px; color:#9aa6bd; font-weight:400;\">%3</span></p>")
                    .arg(style.accent, style.title,
                         store.isComplete(i + 1)
                             ? QString::fromUtf8("решена")
                             : QString::fromUtf8("пока нет решений"));
        html += "<p style=\"margin:0; color:#d5dce9;\">";
        if (records.isEmpty()) {
            html += QString::fromUtf8("Рекордов ещё нет. Реши задачку — твоё время попадёт в топ-10.");
        } else {
            html += QString::fromUtf8("Топ-10 по времени:");
            for (int r = 0; r < records.size(); ++r) {
                const bool leader = r == 0;
                const QString entry = QString::fromUtf8("%1. %2").arg(r + 1).arg(records[r].name);
                html += QString::fromUtf8("<br><span style=\"color:%1; font-weight:%2;\">%3</span>"
                                          " <span style=\"color:#9aa6bd;\">— %4</span>")
                            .arg(leader ? "#eac477" : "#f6f7fb",
                                 leader ? "700" : "400",
                                 entry.toHtmlEscaped(),
                                 formatTime(records[r].ms));
            }
        }
        html += "</p>";
    }
    summary->setText(html);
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
