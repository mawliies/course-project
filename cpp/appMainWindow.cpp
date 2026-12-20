#include "appMainWindow.h"

#include "restaurantManager.h"
#include "fileManager.h"
#include "menuObject.h"
#include "dish.h"
#include "drink.h"
#include "client.h"
#include "employee.h"
#include "ingredient.h"
#include "nutritionAdvisor.h"
#include "nutritionRequest.h"
#include "orderBuilder.h"
#include "nutritionValue.h"
#include "diningTable.h"
#include "AllExceptions.h"


#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QByteArray>
#include <QCloseEvent>
#include <QFontMetrics>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QAbstractButton>
#include <QColor>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QStringList>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QScrollArea>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QGridLayout>
#include <QDoubleSpinBox>
#include <QListWidget>
#include <QMenu>
#include <QToolButton>
#include <QSignalBlocker>

#include <algorithm>
#include <exception>
#include <initializer_list>

namespace {
    QString q(const std::string& value) {
        return QString::fromUtf8(value.data(), static_cast<int>(value.size()));
    }

    QString money(float value) {
        return QString::number(value, 'f', 2) + " BYN";
    }

    QString orderStatusText(OrderStatus status) {
        return q(orderStatusName(status));
    }

    QFrame* makePanel(const QString& objectName = QStringLiteral("Panel")) {
        auto* panel = new QFrame;
        panel->setObjectName(objectName);
        panel->setFrameShape(QFrame::NoFrame);
        return panel;
    }

    QLabel* heading(const QString& text) {
        auto* label = new QLabel(text);
        label->setObjectName("SectionTitle");
        return label;
    }

    QPushButton* actionButton(const QString& text, bool primary = false) {
        auto* button = new QPushButton(text);
        button->setObjectName(primary ? "PrimaryButton" : "SecondaryButton");
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(42);
        return button;
    }

    void configureTable(QTableWidget* table) {
        // The rounded frame is drawn by the style sheet; the viewports must not paint a
        // rectangular background over its corners.
        table->viewport()->setAutoFillBackground(false);
        table->horizontalHeader()->viewport()->setAutoFillBackground(false);
        table->setAlternatingRowColors(true);
        table->setSelectionMode(QAbstractItemView::NoSelection);
        table->setFocusPolicy(Qt::NoFocus);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->verticalHeader()->setVisible(false);
        table->verticalHeader()->setDefaultSectionSize(46);
        table->horizontalHeader()->setStretchLastSection(false);
        table->horizontalHeader()->setHighlightSections(false);
        table->setShowGrid(false);
    }

    void configureColumns(QTableWidget* table, int stretchColumn, std::initializer_list<int> centeredColumns = {}, std::initializer_list<int> rightColumns = {}) {
        for (int column = 0; column < table->columnCount(); ++column) {
            table->horizontalHeader()->setSectionResizeMode(column, column == stretchColumn ? QHeaderView::Stretch : QHeaderView::ResizeToContents);
            Qt::Alignment alignment = Qt::AlignLeft;
            if (std::find(centeredColumns.begin(), centeredColumns.end(), column) != centeredColumns.end())
                alignment = Qt::AlignHCenter;
            else if (std::find(rightColumns.begin(), rightColumns.end(), column) != rightColumns.end())
                alignment = Qt::AlignRight;
            if (auto* headerItem = table->horizontalHeaderItem(column))
                headerItem->setTextAlignment(alignment | Qt::AlignVCenter);
        }
    }

    void configureActionColumn(QTableWidget* table) {
        const int column = table->columnCount() - 1;
        table->horizontalHeader()->setSectionResizeMode(column, QHeaderView::Fixed);
        table->setColumnWidth(column, 150);
    }

    void alignCells(QTableWidget* table) {
        for (int column = 0; column < table->columnCount(); ++column) {
            const auto* headerItem = table->horizontalHeaderItem(column);
            if (!headerItem)
                continue;
            const Qt::Alignment alignment = Qt::Alignment(headerItem->textAlignment());
            for (int row = 0; row < table->rowCount(); ++row)
                if (auto* item = table->item(row, column))
                    item->setTextAlignment(alignment);
        }
    }

    QWidget* wrapRowWidget(QWidget* inner) {
        auto* holder = new QWidget;
        auto* layout = new QHBoxLayout(holder);
        layout->setContentsMargins(8, 3, 8, 3);
        inner->setFixedHeight(30);
        inner->setMinimumWidth(122);
        layout->addWidget(inner, 0, Qt::AlignRight | Qt::AlignVCenter);
        return holder;
    }

    QToolButton* makeRowActions() {
        auto* button = new QToolButton;
        button->setObjectName("RowMenuButton");
        button->setText("Actions  ▾");
        button->setCursor(Qt::PointingHandCursor);
        button->setPopupMode(QToolButton::InstantPopup);
        button->setMenu(new QMenu(button));
        return button;
    }

    QHBoxLayout* makeTabToolbar(const QString& hint, QPushButton* addButton = nullptr) {
        auto* toolbar = new QHBoxLayout;
        toolbar->setSpacing(14);
        auto* hintLabel = new QLabel(hint);
        hintLabel->setObjectName("HintText");
        hintLabel->setWordWrap(true);
        toolbar->addWidget(hintLabel, 1);
        if (addButton) {
            addButton->setMinimumHeight(38);
            toolbar->addWidget(addButton, 0, Qt::AlignRight);
        }
        return toolbar;
    }

    QString ingredientUnit(MeasureUnit unit) {
        return unit == MeasureUnit::gram ? "g" : "ml";
    }

}
AppMainWindow::AppMainWindow(RestaurantManager& manager, FileManager& fileManager, QWidget* parent) : QMainWindow(parent), manager_(manager), fileManager_(fileManager) {
    setWindowTitle("ARCANUM — Beyond the Stars");
    setMinimumSize(1180, 760);
    resize(1440, 900);
    setWindowIcon(QIcon(":/images/arcanum_emblem.png"));

    pages_ = new QStackedWidget(this);
    pages_->setObjectName("AppRoot");
    setCentralWidget(pages_);

    welcomePage_ = createWelcomePage();
    pages_->addWidget(welcomePage_);
    pages_->setCurrentWidget(welcomePage_);
    applyCustomerSession();
}

QWidget* AppMainWindow::createWelcomePage() {
    auto* page = new QWidget;
    page->setObjectName("WelcomePage");

    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(54, 30, 54, 28);
    root->setSpacing(20);

    auto* topBar = new QHBoxLayout;
    auto* emblem = new QLabel;
    emblem->setObjectName("HeaderEmblem");
    emblem->setPixmap(QPixmap(":/images/arcanum_emblem.png").scaled(58, 58, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    topBar->addWidget(emblem);

    auto* brandBlock = new QVBoxLayout;
    auto* brand = new QLabel("ARCANUM");
    brand->setObjectName("BrandTitle");
    auto* brandCaption = new QLabel("CELESTIAL DINING HOUSE");
    brandCaption->setObjectName("BrandCaption");
    brandBlock->addWidget(brand);
    brandBlock->addWidget(brandCaption);
    topBar->addLayout(brandBlock);
    topBar->addStretch();

    welcomeAccountButton_ = actionButton("SIGN IN / REGISTER");
    connect(welcomeAccountButton_, &QPushButton::clicked, this, [this]() { openCustomerAccount(); });
    topBar->addWidget(welcomeAccountButton_);

    auto* headerAbout = actionButton("ABOUT ARCANUM");
    connect(headerAbout, &QPushButton::clicked, this, [this]() { showAboutDialog(); });
    topBar->addWidget(headerAbout);
    root->addLayout(topBar);

    auto* hero = makePanel("HeroPanel");
    hero->setMinimumHeight(570);
    auto* heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(54, 48, 42, 42);
    heroLayout->setSpacing(28);

    auto* copy = new QVBoxLayout;
    copy->setSpacing(18);
    auto* eyebrow = new QLabel("A PLACE BETWEEN WORLDS");
    eyebrow->setObjectName("Eyebrow");
    copy->addWidget(eyebrow);

    auto* title = new QLabel("ARCANUM");
    title->setObjectName("HeroTitle");
    copy->addWidget(title);

    auto* subtitle = new QLabel("A constellation of unforgettable flavours");
    subtitle->setObjectName("HeroSubtitle");
    subtitle->setWordWrap(true);
    copy->addWidget(subtitle);

    auto* description = new QLabel("Welcome to a place where refined cuisine meets the beauty of the night sky.\nExplore the menu, choose your table, and make the evening extraordinary.");
    description->setObjectName("BodyText");
    description->setWordWrap(true);
    description->setMaximumWidth(620);
    copy->addWidget(description);
    copy->addSpacing(14);

    welcomeStatusLabel_ = new QLabel;
    welcomeStatusLabel_->setObjectName("Eyebrow");
    copy->addWidget(welcomeStatusLabel_);

    auto* orderButton = actionButton("START YOUR ORDER", true);
    orderButton->setMinimumWidth(290);
    orderButton->setMinimumHeight(54);
    connect(orderButton, &QPushButton::clicked, this, [this]() { openOrderPage(); });
    copy->addWidget(orderButton, 0, Qt::AlignLeft);

    auto* managerButton = actionButton("MANAGER SIGN IN");
    managerButton->setMinimumWidth(290);
    managerButton->setMinimumHeight(50);
    connect(managerButton, &QPushButton::clicked, this, [this]() { openManagerLogin(); });
    copy->addWidget(managerButton, 0, Qt::AlignLeft);
    copy->addStretch();
    heroLayout->addLayout(copy, 3);

    auto* emblemColumn = new QVBoxLayout;
    emblemColumn->addStretch();
    auto* largeEmblem = new QLabel;
    largeEmblem->setAlignment(Qt::AlignCenter);
    largeEmblem->setPixmap(QPixmap(":/images/arcanum_emblem.png").scaled(330, 330, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    emblemColumn->addWidget(largeEmblem, 0, Qt::AlignCenter);
    auto* motto = new QLabel("✦  PER ASPERA AD ASTRA  ✦");
    motto->setObjectName("Motto");
    motto->setAlignment(Qt::AlignCenter);
    emblemColumn->addWidget(motto);
    emblemColumn->addStretch();
    heroLayout->addLayout(emblemColumn, 2);

    root->addWidget(hero, 1);

    auto* footer = new QHBoxLayout;
    auto* footerText = new QLabel("ARCANUM  •  A DINING HOUSE BEYOND THE STARS");
    footerText->setObjectName("FooterText");
    footer->addWidget(footerText);
    footer->addStretch();
    auto* version = new QLabel("EST. 2026");
    version->setObjectName("FooterText");
    footer->addWidget(version);
    root->addLayout(footer);
    return page;
}

void AppMainWindow::showAboutDialog() {
    QDialog dialog(this);
    dialog.setWindowTitle("About ARCANUM");
    dialog.setMinimumWidth(620);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(30, 28, 30, 26);

    auto* logo = new QLabel;
    logo->setAlignment(Qt::AlignCenter);
    logo->setPixmap(QPixmap(":/images/arcanum_emblem.png").scaled(112, 112, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    layout->addWidget(logo);
    auto* title = heading("ARCANUM — The Art of Experience");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    auto* text = new QLabel("ARCANUM is a premium dining house inspired by the night sky, the symbolism of the Sun and Moon, and antique celestial charts.\n\nOur concept is built around attention to detail: a thoughtful menu, a calm atmosphere, refined presentation, and signature non-alcoholic drinks. Every menu item has a name inspired by constellations and celestial phenomena.");
    text->setObjectName("BodyText");
    text->setWordWrap(true);
    layout->addWidget(text);

    auto* closeButton = actionButton("CLOSE", true);
    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(closeButton);
    dialog.exec();
}

void AppMainWindow::openOrderPage() {
    if (currentCustomerPhone_.isEmpty() && !showCustomerAuthDialog())
        return;
    if (!orderPage_) {
        orderPage_ = createOrderPage();
        pages_->addWidget(orderPage_);
    }
    rebuildMenuCards();
    refreshCart();
    applyCustomerSession();
    pages_->setCurrentWidget(orderPage_);
}

QWidget* AppMainWindow::createOrderPage() {
    auto* page = new QWidget;
    page->setObjectName("AppPage");
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(26, 22, 26, 22);
    root->setSpacing(16);

    auto* header = new QHBoxLayout;
    auto* backButton = actionButton("←  HOME");
    connect(backButton, &QPushButton::clicked, this, [this]() { returnToWelcome(); });
    header->addWidget(backButton);
    header->addStretch();
    auto* title = heading("PLACE YOUR ORDER");
    header->addWidget(title);
    header->addStretch();
    visitorLabel_ = new QLabel;
    visitorLabel_->setObjectName("HintText");
    header->addWidget(visitorLabel_);
    auto* accountButton = actionButton("MY ACCOUNT");
    connect(accountButton, &QPushButton::clicked, this, [this]() { openCustomerAccount(); });
    header->addWidget(accountButton);
    root->addLayout(header);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(16);

    auto* catalogPanel = makePanel();
    auto* catalogLayout = new QVBoxLayout(catalogPanel);
    catalogLayout->setContentsMargins(20, 20, 20, 20);
    catalogLayout->setSpacing(12);
    auto* catalogHeader = new QHBoxLayout;
    catalogHeader->addWidget(heading("RESTAURANT MENU"));
    catalogHeader->addStretch();
    auto* catalogCaption = new QLabel("✦  ARCANUM SELECTION");
    catalogCaption->setObjectName("HintText");
    catalogHeader->addWidget(catalogCaption);
    auto* nutritionButton = actionButton("FIND MY NUTRITION MATCH", true);
    nutritionButton->setMinimumHeight(38);
    connect(nutritionButton, &QPushButton::clicked, this, [this]() { openNutritionAdvisor(); });
    catalogHeader->addWidget(nutritionButton);
    catalogLayout->addLayout(catalogHeader);

    auto* menuTabs = new QTabWidget;
    auto createMenuPage = [](QVBoxLayout** cardsLayout) {
        auto* page = new QWidget;
        auto* pageLayout = new QVBoxLayout(page);
        pageLayout->setContentsMargins(6, 6, 6, 6);
        pageLayout->setSpacing(8);
        auto* scrollArea = new QScrollArea;
        scrollArea->setWidgetResizable(true);
        scrollArea->setFrameShape(QFrame::NoFrame);
        auto* content = new QWidget;
        *cardsLayout = new QVBoxLayout(content);
        (*cardsLayout)->setContentsMargins(2, 2, 6, 2);
        (*cardsLayout)->setSpacing(10);
        scrollArea->setWidget(content);
        pageLayout->addWidget(scrollArea, 1);
        return page;
        };
    auto createSplitMenuPage = [&createMenuPage](QVBoxLayout** dishesLayout, QVBoxLayout** drinksLayout, QLabel** statusLabel) {
        auto* page = new QWidget;
        auto* pageLayout = new QVBoxLayout(page);
        pageLayout->setContentsMargins(6, 6, 6, 6);
        pageLayout->setSpacing(8);
        if (statusLabel) {
            *statusLabel = new QLabel;
            (*statusLabel)->setObjectName("HintText");
            (*statusLabel)->setWordWrap(true);
            pageLayout->addWidget(*statusLabel);
        }
        auto* sectionTabs = new QTabWidget;
        sectionTabs->setObjectName("SectionTabs");
        sectionTabs->addTab(createMenuPage(dishesLayout), "Dishes");
        sectionTabs->addTab(createMenuPage(drinksLayout), "Drinks");
        pageLayout->addWidget(sectionTabs, 1);
        return page;
        };
    menuTabs->addTab(createSplitMenuPage(&mainMenuCardsLayout_, &drinksMenuCardsLayout_, nullptr), "Main Menu");
    menuTabs->addTab(createSplitMenuPage(&seasonalMenuCardsLayout_, &seasonalDrinksCardsLayout_, &seasonalMenuStatusLabel_), "Seasonal Menu");
    catalogLayout->addWidget(menuTabs, 1);
    columns->addWidget(catalogPanel, 1);

    auto* basketPanel = makePanel();
    basketPanel->setMinimumWidth(285);
    basketPanel->setMaximumWidth(340);
    auto* basketLayout = new QVBoxLayout(basketPanel);
    basketLayout->setContentsMargins(18, 20, 18, 20);
    basketLayout->setSpacing(12);
    basketLayout->addWidget(heading("YOUR ORDER"));
    cartTable_ = new QTableWidget(0, 4);
    cartTable_->setHorizontalHeaderLabels({ "Item", "Qty", "Subtotal", "" });
    configureTable(cartTable_);
    cartTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    cartTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    cartTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    cartTable_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    cartTable_->setColumnWidth(3, 36);
    basketLayout->addWidget(cartTable_, 1);

    auto* subtotalRow = new QHBoxLayout;
    subtotalRow->addWidget(new QLabel("SUBTOTAL"));
    subtotalRow->addStretch();
    totalLabel_ = new QLabel("0.00 BYN");
    totalLabel_->setObjectName("TotalLabel");
    subtotalRow->addWidget(totalLabel_);
    basketLayout->addLayout(subtotalRow);

    auto* redemptionTitle = heading("LOYALTY REDEMPTION");
    basketLayout->addWidget(redemptionTitle);
    bonusAvailabilityLabel_ = new QLabel("Sign in to redeem points. 100 points = 1 BYN.");
    bonusAvailabilityLabel_->setObjectName("HintText");
    bonusAvailabilityLabel_->setWordWrap(true);
    basketLayout->addWidget(bonusAvailabilityLabel_);
    auto* redemptionRow = new QHBoxLayout;
    redemptionRow->addWidget(new QLabel("Points to use"));
    redemptionRow->addStretch();
    redeemPointsSpin_ = new QSpinBox;
    redeemPointsSpin_->setRange(0, 0);
    redeemPointsSpin_->setMaximumWidth(110);
    redeemPointsSpin_->setEnabled(false);
    redemptionRow->addWidget(redeemPointsSpin_);
    basketLayout->addLayout(redemptionRow);

    auto* discountRow = new QHBoxLayout;
    discountRow->addWidget(new QLabel("LOYALTY DISCOUNT"));
    discountRow->addStretch();
    loyaltyDiscountLabel_ = new QLabel("0.00 BYN");
    discountRow->addWidget(loyaltyDiscountLabel_);
    basketLayout->addLayout(discountRow);

    auto* dueRow = new QHBoxLayout;
    dueRow->addWidget(new QLabel("AMOUNT DUE"));
    dueRow->addStretch();
    payableTotalLabel_ = new QLabel("0.00 BYN");
    payableTotalLabel_->setObjectName("TotalLabel");
    dueRow->addWidget(payableTotalLabel_);
    basketLayout->addLayout(dueRow);
    connect(redeemPointsSpin_, qOverload<int>(&QSpinBox::valueChanged), this,
        [this](int) { refreshCart(); });

    auto* checkoutButton = actionButton("CONFIRM ORDER", true);
    checkoutButton->setMinimumHeight(48);
    connect(checkoutButton, &QPushButton::clicked, this, [this]() { handleCheckout(); });
    basketLayout->addWidget(checkoutButton);
    auto* clearButton = actionButton("CLEAR BASKET");
    connect(clearButton, &QPushButton::clicked, this, [this]() { cart_.clear(); refreshCart(); });
    basketLayout->addWidget(clearButton);
    columns->addWidget(basketPanel);

    root->addLayout(columns, 1);
    return page;
}

void AppMainWindow::rebuildMenuCards() {
    auto clearCards = [](QVBoxLayout* layout) {
        if (!layout)
            return;
        while (QLayoutItem* item = layout->takeAt(0)) {
            if (QWidget* widget = item->widget())
                widget->deleteLater();
            delete item;
        }
        };

    clearCards(mainMenuCardsLayout_);
    clearCards(drinksMenuCardsLayout_);
    clearCards(seasonalMenuCardsLayout_);
    clearCards(seasonalDrinksCardsLayout_);

    const SeasonalMenuState seasonalState = manager_.getSeasonalMenuState();
    const bool seasonalAvailable = seasonalState == SeasonalMenuState::Active;

    if (seasonalMenuStatusLabel_) {
        const SeasonalMenu& seasonal = manager_.getSeasonalMenu();
        if (seasonalState == SeasonalMenuState::Active) {
            seasonalMenuStatusLabel_->setText("The seasonal selection is currently available.");
        }
        else if (seasonalState == SeasonalMenuState::Scheduled) {
            seasonalMenuStatusLabel_->setText(
                QString("The seasonal selection is not currently active. It is scheduled for %1.%2.%3 – %4.%5.%6.")
                .arg(seasonal.getDayBegin(), 2, 10, QChar('0'))
                .arg(seasonal.getMonthBegin(), 2, 10, QChar('0'))
                .arg(seasonal.getYearBegin())
                .arg(seasonal.getDayEnd(), 2, 10, QChar('0'))
                .arg(seasonal.getMonthEnd(), 2, 10, QChar('0'))
                .arg(seasonal.getYearEnd()));
        }
        else {
            seasonalMenuStatusLabel_->setText("No seasonal menu period has been configured yet.");
        }
    }

    auto populate = [this](const std::vector<const MenuObject*>& items, QVBoxLayout* layout, bool canOrder) {
        if (!layout)
            return;
        if (items.empty()) {
            auto* empty = new QLabel("No items are currently listed in this section.");
            empty->setObjectName("HintText");
            layout->addWidget(empty);
            layout->addStretch();
            return;
        }

        for (const MenuObject* object : items) {
            if (!object)
                continue;
            auto* card = makePanel("MenuCard");
            auto* row = new QHBoxLayout(card);
            row->setContentsMargins(14, 12, 14, 12);
            row->setSpacing(12);

            auto* info = new QVBoxLayout;
            auto* name = new QLabel(q(object->getTitle()));
            name->setObjectName("MenuItemTitle");
            name->setObjectName("MenuItemTitle");
            QStringList ingredientNames;

            const auto& recipeIngredients =
                object->getRecipe().getIngredients();

            for (const RecipeIngredient& recipeIngredient : recipeIngredients) {

                const Ingredient* ingredient =
                    manager_.getCatalog().findById(recipeIngredient.ingredientId);

                if (!ingredient)
                    continue;

                const QString amount =
                    QString::number(recipeIngredient.amount, 'g', 4);

                ingredientNames << QString("%1 (%2 %3)")
                    .arg(q(ingredient->getName()))
                    .arg(amount)
                    .arg(ingredientUnit(ingredient->getUnit()));

            }

            QLabel* ingredientsLabel = nullptr;

            if (!ingredientNames.isEmpty()) {
                ingredientsLabel = new QLabel("Ingredients: " + ingredientNames.join(" • "));
                ingredientsLabel->setObjectName("HintText");
                ingredientsLabel->setWordWrap(true);
            }

            auto* category = new QLabel(q(object->getCategory()));
            category->setObjectName("MenuItemCategory");
            category->setObjectName("MenuItemCategory");
            QString detail;
            if (const auto* dish = dynamic_cast<const Dish*>(object))
                detail = QString("Preparation: %1 min  •  %2 g").arg(dish->getTime()).arg(dish->getWeight());
            else if (const auto* drink = dynamic_cast<const Drink*>(object))
                detail = QString("Volume: %1 ml  •  %2")
                .arg(drink->getVolume()).arg(drink->getIsCold() ? "chilled" : "warm");
            auto* details = new QLabel(detail);
            details->setObjectName("HintText");
            info->addWidget(name);

            if (ingredientsLabel)
                info->addWidget(ingredientsLabel);

            info->addWidget(category);
            info->addWidget(details);
            row->addLayout(info, 1);

            auto* controls = new QVBoxLayout;
            auto* price = new QLabel(money(object->getPrice()));
            price->setObjectName("MenuItemPrice");
            price->setAlignment(Qt::AlignRight);
            auto* quantity = new QSpinBox;
            quantity->setRange(1, 20);
            quantity->setValue(1);
            quantity->setMaximumWidth(82);
            auto* addButton = actionButton("ADD", true);
            addButton->setMinimumWidth(112);
            addButton->setMinimumHeight(36);
            addButton->setEnabled(canOrder);
            if (!canOrder)
                addButton->setToolTip("This seasonal menu is outside its active period.");
            connect(addButton, &QPushButton::clicked, this,
                [this, object, quantity]() { addToCart(object, quantity->value()); });
            controls->addWidget(price, 0, Qt::AlignRight);
            controls->addWidget(quantity, 0, Qt::AlignRight);
            controls->addWidget(addButton, 0, Qt::AlignRight);
            row->addLayout(controls);
            layout->addWidget(card);
        }
        layout->addStretch();
        };

    populate(manager_.getMainMenuDishes(), mainMenuCardsLayout_, true);
    populate(manager_.getMainMenuDrinks(), drinksMenuCardsLayout_, true);
    populate(manager_.getSeasonalMenuDishes(), seasonalMenuCardsLayout_, seasonalAvailable);
    populate(manager_.getSeasonalMenuDrinks(), seasonalDrinksCardsLayout_, seasonalAvailable);
}

void AppMainWindow::addToCart(const MenuObject* item, int quantity) {
    cart_.add(item, quantity);
    refreshCart();
}

void AppMainWindow::refreshCart() {
    if (!cartTable_ || !totalLabel_)
        return;

    cartTable_->setRowCount(0);
    const std::vector<CartEntry>& entries = cart_.getEntries();
    for (int index = 0; index < static_cast<int>(entries.size()); ++index) {
        const CartEntry& entry = entries[static_cast<std::size_t>(index)];
        if (!entry.item)
            continue;
        const int row = cartTable_->rowCount();
        cartTable_->insertRow(row);
        cartTable_->setItem(row, 0, new QTableWidgetItem(q(entry.item->getTitle())));
        cartTable_->setItem(row, 1, new QTableWidgetItem(QString::number(entry.quantity)));
        cartTable_->setItem(row, 2, new QTableWidgetItem(money(entry.item->getPrice() * entry.quantity)));
        auto* remove = new QPushButton("×");
        remove->setObjectName("SmallDangerButton");
        remove->setCursor(Qt::PointingHandCursor);
        connect(remove, &QPushButton::clicked, this, [this, index]() {
            cart_.removeAt(index);
            refreshCart();
            });
        cartTable_->setCellWidget(row, 3, remove);
    }
    const float subtotal = cart_.calculateSubtotal();
    totalLabel_->setText(money(subtotal));

    const std::string phone = currentCustomerPhone_.toStdString();
    const int availablePoints = manager_.getClientPoints(phone);
    const int maximumRedeemable = manager_.calculateRedeemableLimit(phone, subtotal);

    int pointsToRedeem = 0;
    if (redeemPointsSpin_) {
        const QSignalBlocker blocker(redeemPointsSpin_);
        redeemPointsSpin_->setMaximum(maximumRedeemable);
        if (currentCustomerPhone_.isEmpty())
            redeemPointsSpin_->setValue(0);
        redeemPointsSpin_->setEnabled(maximumRedeemable > 0);
        pointsToRedeem = redeemPointsSpin_->value();
    }
    const float discount = LoyaltyPolicy::calculateDiscount(pointsToRedeem);
    const float amountDue = std::max(0.0f, subtotal - discount);
    if (loyaltyDiscountLabel_)
        loyaltyDiscountLabel_->setText("− " + money(discount));
    if (payableTotalLabel_)
        payableTotalLabel_->setText(money(amountDue));
    if (bonusAvailabilityLabel_) {
        if (currentCustomerPhone_.isEmpty())
            bonusAvailabilityLabel_->setText("Sign in to redeem points. 100 points = 1 BYN.");
        else
            bonusAvailabilityLabel_->setText(QString("Available balance: %1 points. 100 points = 1 BYN.")
                .arg(availablePoints));
    }
}

bool AppMainWindow::askGuestsAndTable(int& guestCount, int& tableNumber) {
    const int largestCapacity = manager_.getLargestTableCapacity();

    QDialog dialog(this);
    dialog.setObjectName("TableDialog");
    dialog.setWindowTitle("Choose your table");
    dialog.setMinimumWidth(420);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->setSpacing(10);
    layout->addWidget(heading("YOUR TABLE"));

    layout->addWidget(new QLabel("How many guests will be dining?"));
    auto* guestSpin = new QSpinBox;
    guestSpin->setRange(1, largestCapacity);
    guestSpin->setValue(std::min(2, largestCapacity));
    layout->addWidget(guestSpin);

    layout->addWidget(new QLabel("Table"));
    auto* tableBox = new QComboBox;
    layout->addWidget(tableBox);
    auto* hint = new QLabel;
    hint->setObjectName("HintText");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    auto* buttons = new QHBoxLayout;
    auto* cancelButton = actionButton("CANCEL");
    auto* confirmButton = actionButton("PLACE ORDER", true);
    buttons->addWidget(cancelButton);
    buttons->addWidget(confirmButton);
    layout->addLayout(buttons);

    auto refreshTables = [this, guestSpin, tableBox, hint, confirmButton]() {
        tableBox->clear();
        for (const DiningTable* table : manager_.getSuitableTables(guestSpin->value()))
            if (table)
                tableBox->addItem(QString("Table %1  •  %2 seats").arg(table->getNumber()).arg(table->getCapacity()), table->getNumber());
        const bool hasTables = tableBox->count() > 0;
        tableBox->setEnabled(hasTables);
        confirmButton->setEnabled(hasTables);
        hint->setText(hasTables ? "We suggest the most suitable free table for your party."
            : "No free table can accommodate this party size right now.");
        };
    connect(guestSpin, qOverload<int>(&QSpinBox::valueChanged), &dialog, [refreshTables](int) { refreshTables(); });
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(confirmButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    refreshTables();

    if (dialog.exec() != QDialog::Accepted || tableBox->currentIndex() < 0)
        return false;
    guestCount = guestSpin->value();
    tableNumber = tableBox->currentData().toInt();
    return true;
}

void AppMainWindow::handleCheckout() {
    const std::string phone = currentCustomerPhone_.toStdString();
    if (!manager_.findClient(phone)) {
        QMessageBox::warning(this, "Sign in required", "Sign in to your customer account to place an order.");
        returnToWelcome();
        return;
    }
    if (cart_.isEmpty()) {
        QMessageBox::warning(this, "Your basket is empty", "Add at least one menu item.");
        return;
    }

    int guestCount = 0;
    int tableNumber = 0;
    if (!askGuestsAndTable(guestCount, tableNumber))
        return;

    int newOrderIndex = -1;
    const int pointsToRedeem = redeemPointsSpin_ ? redeemPointsSpin_->value() : 0;
    try {
        newOrderIndex = manager_.placeOrder(phone, cart_, guestCount, tableNumber, pointsToRedeem);

        if (!persist("New order created for " + currentCustomerPhone_, true))
            throw InvalidOperationException("The order was created, but the database could not be saved.");

        const Order& order = manager_.findOrder(newOrderIndex);
        QString waiterLine;
        if (const Person* waiter = manager_.findPerson(order.getWaiterPhoneNumber()))
            waiterLine = "\nYour waiter: " + q(waiter->getFullName());
        QMessageBox::information(this, "Order confirmed",
            QString("Your order has been placed!\n\nOrder number: %1\nTable: %2\nGuests: %3%4\nTotal: %5\n\nThank you for choosing ARCANUM.")
            .arg(newOrderIndex + 1)
            .arg(tableNumber)
            .arg(guestCount)
            .arg(waiterLine)
            .arg(money(order.calculatePayableTotal())));

        cart_.clear();
        if (redeemPointsSpin_)
            redeemPointsSpin_->setValue(0);
        refreshCart();
        refreshCustomerProfile();
    }
    catch (const std::exception& error) {
        if (newOrderIndex >= 0)
            manager_.cancelPlacedOrder(newOrderIndex, phone, pointsToRedeem);
        QMessageBox::critical(this, "Could not place order", QString::fromUtf8(error.what()));
    }
}

void AppMainWindow::openManagerLogin() {
    QDialog dialog(this);
    dialog.setObjectName("LoginDialog");
    dialog.setWindowTitle("Manager Sign In");
    dialog.setMinimumWidth(420);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->addWidget(heading("MANAGEMENT ACCESS"));

    auto* form = new QFormLayout;
    auto* username = new QLineEdit;
    username->setPlaceholderText("Username");
    auto* password = new QLineEdit;
    password->setPlaceholderText("Password");
    password->setEchoMode(QLineEdit::Password);
    form->addRow("Username", username);
    form->addRow("Password", password);
    layout->addLayout(form);
    auto* note = new QLabel("This area is restricted to authorised restaurant managers.");
    note->setObjectName("HintText");
    note->setWordWrap(true);
    layout->addWidget(note);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("SIGN IN");
    buttons->button(QDialogButtonBox::Cancel)->setText("CANCEL");
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted)
        return;

    if (!manager_.verifyManagerCredentials(fileManager_, username->text().trimmed().toStdString(), password->text().toStdString())) {
        QMessageBox::warning(this, "Access denied", "Incorrect username or password.");
        return;
    }

    if (!managerPage_) {
        managerPage_ = createManagerPage();
        pages_->addWidget(managerPage_);
    }
    refreshManagerDashboard();
    pages_->setCurrentWidget(managerPage_);
    persist("Manager signed in");
}

QWidget* AppMainWindow::createManagerPage() {
    auto* page = new QWidget;
    page->setObjectName("AppPage");
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(26, 22, 26, 22);
    root->setSpacing(14);

    auto* header = new QHBoxLayout;
    auto* back = actionButton("←  HOME");
    connect(back, &QPushButton::clicked, this, [this]() { returnToWelcome(); });
    header->addWidget(back);
    header->addStretch();
    header->addWidget(heading("MANAGEMENT DASHBOARD"));
    header->addStretch();
    auto* report = actionButton("GENERATE REPORT", true);
    connect(report, &QPushButton::clicked, this, [this]() {
        try {
            fileManager_.generateReport(manager_);
            fileManager_.writeLog("Manager generated report");
            QMessageBox::information(this, "Report generated",
                "The report has been saved to data/restaurant_report.txt.");
        }
        catch (const std::exception& error) {
            QMessageBox::critical(this, "Report error", QString::fromUtf8(error.what()));
        }
        });
    header->addWidget(report);
    root->addLayout(header);

    auto* tabs = new QTabWidget;
    tabs->setObjectName("ManagerTabs");

    auto* overview = new QWidget;
    auto* overviewLayout = new QVBoxLayout(overview);
    overviewLayout->setContentsMargins(18, 18, 18, 18);
    auto* metrics = new QHBoxLayout;
    overviewOrdersLabel_ = new QLabel;
    overviewTablesLabel_ = new QLabel;
    overviewMenuLabel_ = new QLabel;
    for (QLabel* label : { overviewOrdersLabel_, overviewTablesLabel_, overviewMenuLabel_ }) {
        label->setObjectName("MetricCard");
        label->setMinimumHeight(120);
        label->setAlignment(Qt::AlignCenter);
        metrics->addWidget(label, 1);
    }
    overviewLayout->addLayout(metrics);
    auto* overviewNote = new QLabel("Restaurant metrics are calculated from the local database.\n"
        "Order and table changes are automatically saved in the data folder.");
    overviewNote->setObjectName("BodyText");
    overviewNote->setWordWrap(true);
    overviewLayout->addWidget(overviewNote);
    overviewLayout->addStretch();
    tabs->addTab(overview, "Overview");

    auto* ordersPage = new QWidget;
    auto* ordersLayout = new QVBoxLayout(ordersPage);
    ordersLayout->addLayout(makeTabToolbar("Workflow: New → Preparing → Ready → Served (paid). An order can be cancelled until it is served. Use the Actions menu at the end of a row."));
    managerOrdersTable_ = new QTableWidget(0, 12);
    managerOrdersTable_->setHorizontalHeaderLabels({ "#", "Customer", "Waiter", "Guests", "Table", "Status", "Subtotal", "Discount", "Points used", "Points earned", "Amount due", "" });
    configureTable(managerOrdersTable_);
    configureColumns(managerOrdersTable_, 1, { 0, 3, 4 }, { 6, 7, 8, 9, 10 });
    configureActionColumn(managerOrdersTable_);
    ordersLayout->addWidget(managerOrdersTable_, 1);
    tabs->addTab(ordersPage, "Orders");

    auto* tablesPage = new QWidget;
    auto* tablesLayout = new QVBoxLayout(tablesPage);
    auto* addTableButton = actionButton("+  ADD TABLE", true);
    connect(addTableButton, &QPushButton::clicked, this, [this]() { addDiningTable(); });
    tablesLayout->addLayout(makeTabToolbar("Tables of the dining room. An occupied table cannot be removed.", addTableButton));
    managerTablesTable_ = new QTableWidget(0, 5);
    managerTablesTable_->setHorizontalHeaderLabels({ "Table", "Capacity", "Seats occupied", "Status", "" });
    configureTable(managerTablesTable_);
    configureColumns(managerTablesTable_, 3, { 0, 1, 2 });
    configureActionColumn(managerTablesTable_);
    tablesLayout->addWidget(managerTablesTable_, 1);
    tabs->addTab(tablesPage, "Tables");

    auto createMenuTable = []() {
        auto* table = new QTableWidget(0, 5);
        table->setHorizontalHeaderLabels({ "Name", "Type", "Category", "Price", "" });
        configureTable(table);
        configureColumns(table, 0, {}, { 3 });
        configureActionColumn(table);
        return table;
        };

    auto* menuPage = new QWidget;
    auto* menuLayout = new QVBoxLayout(menuPage);
    auto* managerMenuTabs = new QTabWidget;

    auto* mainMenuPage = new QWidget;
    auto* mainMenuLayout = new QVBoxLayout(mainMenuPage);
    auto* addMainItemButton = actionButton("+  ADD ITEM", true);
    connect(addMainItemButton, &QPushButton::clicked, this, [this]() { addMenuItemFromAdmin(false); });
    mainMenuLayout->addLayout(makeTabToolbar("Main menu items are always available for ordering.", addMainItemButton));
    managerMenuTable_ = createMenuTable();
    mainMenuLayout->addWidget(managerMenuTable_, 1);
    managerMenuTabs->addTab(mainMenuPage, "Main Menu");

    auto* seasonalAdminPage = new QWidget;
    auto* seasonalAdminLayout = new QVBoxLayout(seasonalAdminPage);
    QString seasonalHint;
    const SeasonalMenu& configuredSeasonalMenu = manager_.getSeasonalMenu();
    if (configuredSeasonalMenu.isAvailable())
        seasonalHint = "The seasonal menu is currently active.";
    else if (configuredSeasonalMenu.getDayBegin() > 0) {
        seasonalHint = QString("Inactive period: %1.%2.%3 – %4.%5.%6. Seasonal items can be ordered only during their availability period.")
            .arg(configuredSeasonalMenu.getDayBegin(), 2, 10, QChar('0'))
            .arg(configuredSeasonalMenu.getMonthBegin(), 2, 10, QChar('0'))
            .arg(configuredSeasonalMenu.getYearBegin())
            .arg(configuredSeasonalMenu.getDayEnd(), 2, 10, QChar('0'))
            .arg(configuredSeasonalMenu.getMonthEnd(), 2, 10, QChar('0'))
            .arg(configuredSeasonalMenu.getYearEnd());
    }
    else
        seasonalHint = "No seasonal availability period has been configured.";
    auto* addSeasonalButton = actionButton("+  ADD ITEM", true);
    connect(addSeasonalButton, &QPushButton::clicked, this, [this]() { addMenuItemFromAdmin(true); });
    seasonalAdminLayout->addLayout(makeTabToolbar(seasonalHint, addSeasonalButton));
    managerSeasonalMenuTable_ = createMenuTable();
    seasonalAdminLayout->addWidget(managerSeasonalMenuTable_, 1);
    managerMenuTabs->addTab(seasonalAdminPage, "Seasonal Menu");

    menuLayout->addWidget(managerMenuTabs, 1);
    tabs->addTab(menuPage, "Menu");

    auto* ingredientsPage = new QWidget;
    auto* ingredientsLayout = new QVBoxLayout(ingredientsPage);
    auto* addIngredientButton = actionButton("+  ADD INGREDIENT", true);
    connect(addIngredientButton, &QPushButton::clicked, this, [this]() { addIngredientFromAdmin(); });
    ingredientsLayout->addLayout(makeTabToolbar("Nutrition values are given per 100 g or 100 ml of the ingredient.", addIngredientButton));
    managerIngredientsTable_ = new QTableWidget(0, 7);
    managerIngredientsTable_->setHorizontalHeaderLabels({ "Ingredient", "Unit", "Calories", "Protein", "Fat", "Carbs", "" });
    configureTable(managerIngredientsTable_);
    configureColumns(managerIngredientsTable_, 0, { 1 }, { 2, 3, 4, 5 });
    configureActionColumn(managerIngredientsTable_);
    ingredientsLayout->addWidget(managerIngredientsTable_, 1);
    tabs->addTab(ingredientsPage, "Ingredients");

    auto* peoplePage = new QWidget;
    auto* peopleLayout = new QVBoxLayout(peoplePage);
    peopleLayout->addLayout(makeTabToolbar("Registered customers with their loyalty points and restaurant staff."));
    managerPeopleTable_ = new QTableWidget(0, 4);
    managerPeopleTable_->setHorizontalHeaderLabels({ "Full name", "Phone", "Type", "Details" });
    configureTable(managerPeopleTable_);
    configureColumns(managerPeopleTable_, 0);
    peopleLayout->addWidget(managerPeopleTable_, 1);
    tabs->addTab(peoplePage, "Customers and Staff");
    root->addWidget(tabs, 1);
    return page;
}

void AppMainWindow::refreshManagerDashboard() {
    refreshManagerOrders();
    refreshManagerTables();
    refreshManagerMenu();
    refreshManagerIngredients();
    refreshManagerPeople();

    if (overviewOrdersLabel_)
        overviewOrdersLabel_->setText(QString("ORDERS\n\n%1").arg(manager_.getOrdersCount()));
    if (overviewTablesLabel_)
        overviewTablesLabel_->setText(QString("AVAILABLE TABLES\n\n%1 / %2")
            .arg(static_cast<qulonglong>(manager_.getDiningRoom().getAvailableTableCount()))
            .arg(static_cast<qulonglong>(manager_.getDiningRoom().getTableCount())));
    if (overviewMenuLabel_) {
        const auto items = manager_.getAvailableMenuItems();
        overviewMenuLabel_->setText(QString("MENU ITEMS\n\n%1").arg(static_cast<qulonglong>(items.size())));
    }
}

void AppMainWindow::refreshManagerOrders() {
    if (!managerOrdersTable_)
        return;
    managerOrdersTable_->setRowCount(0);
    const auto& orders = manager_.getOrders();
    for (const int index : manager_.getOrderIndicesForManager()) {
        const Order& order = orders[static_cast<std::size_t>(index)];
        const OrderStatus status = order.getStatus();
        const int row = managerOrdersTable_->rowCount();
        managerOrdersTable_->insertRow(row);
        Person* person = manager_.findPerson(order.getClientPhoneNumber());
        Person* waiter = manager_.findPerson(order.getWaiterPhoneNumber());
        managerOrdersTable_->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        managerOrdersTable_->setItem(row, 1, new QTableWidgetItem(person ? q(person->getFullName()) : q(order.getClientPhoneNumber())));
        managerOrdersTable_->setItem(row, 2, new QTableWidgetItem(waiter ? q(waiter->getFullName()) : "—"));
        managerOrdersTable_->setItem(row, 3, new QTableWidgetItem(QString::number(order.getGuestCount())));
        managerOrdersTable_->setItem(row, 4, new QTableWidgetItem(order.hasAssignedTable() ? QString::number(order.getTableNumber()) : "—"));
        auto* statusCell = new QTableWidgetItem(orderStatusText(status));
        if (status == OrderStatus::Served)
            statusCell->setForeground(QColor("#83bd9d"));
        else if (status == OrderStatus::Cancelled)
            statusCell->setForeground(QColor("#d97777"));
        else if (status == OrderStatus::Ready)
            statusCell->setForeground(QColor("#d6b56d"));
        else if (status == OrderStatus::Preparing)
            statusCell->setForeground(QColor("#8db8d8"));
        managerOrdersTable_->setItem(row, 5, statusCell);
        managerOrdersTable_->setItem(row, 6, new QTableWidgetItem(money(order.calculateTotal())));
        managerOrdersTable_->setItem(row, 7, new QTableWidgetItem(money(order.getLoyaltyDiscount())));
        managerOrdersTable_->setItem(row, 8, new QTableWidgetItem(QString::number(order.getRedeemedBonusPoints())));
        managerOrdersTable_->setItem(row, 9, new QTableWidgetItem(QString::number(order.getEarnedPoints())));
        managerOrdersTable_->setItem(row, 10, new QTableWidgetItem(money(order.calculatePayableTotal())));

        auto* actions = makeRowActions();
        QAction* startAction = actions->menu()->addAction("Start preparation");
        QAction* readyAction = actions->menu()->addAction("Mark as ready");
        QAction* servedAction = actions->menu()->addAction("Mark as served (paid)");
        QAction* cancelAction = actions->menu()->addAction("Cancel order");
        actions->menu()->addSeparator();
        QAction* receiptAction = actions->menu()->addAction("Show receipt");
        startAction->setEnabled(status == OrderStatus::New);
        readyAction->setEnabled(status == OrderStatus::Preparing);
        servedAction->setEnabled(status == OrderStatus::Ready);
        cancelAction->setEnabled(status == OrderStatus::New || status == OrderStatus::Preparing || status == OrderStatus::Ready);
        receiptAction->setEnabled(status == OrderStatus::Served);
        connect(startAction, &QAction::triggered, this, [this, index]() { changeOrderStatus(index, static_cast<int>(OrderStatus::Preparing)); });
        connect(readyAction, &QAction::triggered, this, [this, index]() { changeOrderStatus(index, static_cast<int>(OrderStatus::Ready)); });
        connect(servedAction, &QAction::triggered, this, [this, index]() { changeOrderStatus(index, static_cast<int>(OrderStatus::Served)); });
        connect(cancelAction, &QAction::triggered, this, [this, index]() { changeOrderStatus(index, static_cast<int>(OrderStatus::Cancelled)); });
        connect(receiptAction, &QAction::triggered, this, [this, index]() { showReceipt(index); });
        managerOrdersTable_->setCellWidget(row, 11, wrapRowWidget(actions));
    }
    alignCells(managerOrdersTable_);
}

void AppMainWindow::refreshManagerTables() {
    if (!managerTablesTable_)
        return;
    managerTablesTable_->setRowCount(0);
    const auto& tables = manager_.getDiningRoom().getTables();
    for (const auto& pair : tables) {
        const DiningTable& table = pair.second;
        const int number = table.getNumber();
        const int row = managerTablesTable_->rowCount();
        managerTablesTable_->insertRow(row);
        managerTablesTable_->setItem(row, 0, new QTableWidgetItem(QString::number(number)));
        managerTablesTable_->setItem(row, 1, new QTableWidgetItem(QString::number(table.getCapacity())));
        managerTablesTable_->setItem(row, 2, new QTableWidgetItem(QString::number(table.getOccupiedSeats())));
        auto* status = new QTableWidgetItem(table.isAvailable() ? "Available" : "Occupied");
        status->setForeground(table.isAvailable() ? QColor("#83bd9d") : QColor("#d97777"));
        managerTablesTable_->setItem(row, 3, status);

        auto* actions = makeRowActions();
        QAction* removeAction = actions->menu()->addAction("Remove table");
        removeAction->setEnabled(table.isAvailable());
        connect(removeAction, &QAction::triggered, this, [this, number]() { removeDiningTable(number); });
        managerTablesTable_->setCellWidget(row, 4, wrapRowWidget(actions));
    }
    alignCells(managerTablesTable_);
}

void AppMainWindow::refreshManagerMenu() {
    auto populate = [this](QTableWidget* table, const std::vector<const MenuObject*>& items, bool seasonal) {
        if (!table)
            return;
        table->setRowCount(0);
        for (const MenuObject* object : items) {
            if (!object)
                continue;
            const int row = table->rowCount();
            const QString title = q(object->getTitle());
            table->insertRow(row);
            table->setItem(row, 0, new QTableWidgetItem(title));
            table->setItem(row, 1, new QTableWidgetItem(q(object->getType())));
            table->setItem(row, 2, new QTableWidgetItem(q(object->getCategory())));
            table->setItem(row, 3, new QTableWidgetItem(money(object->getPrice())));

            auto* actions = makeRowActions();
            QAction* removeAction = actions->menu()->addAction("Remove from menu");
            connect(removeAction, &QAction::triggered, this, [this, title, seasonal]() { removeMenuItem(title, seasonal); });
            table->setCellWidget(row, 4, wrapRowWidget(actions));
        }
        alignCells(table);
        };
    populate(managerMenuTable_, manager_.getMainMenu().getItems(), false);
    populate(managerSeasonalMenuTable_, manager_.getSeasonalMenu().getItems(), true);
}

void AppMainWindow::refreshManagerIngredients() {
    if (!managerIngredientsTable_)
        return;
    managerIngredientsTable_->setRowCount(0);
    for (const Ingredient& ingredient : manager_.getCatalog().getAll()) {
        const NutritionValue nutrition = ingredient.getNutrition();
        const QString name = q(ingredient.getName());
        const int row = managerIngredientsTable_->rowCount();
        managerIngredientsTable_->insertRow(row);
        managerIngredientsTable_->setItem(row, 0, new QTableWidgetItem(name));
        managerIngredientsTable_->setItem(row, 1, new QTableWidgetItem(ingredientUnit(ingredient.getUnit())));
        managerIngredientsTable_->setItem(row, 2, new QTableWidgetItem(QString::number(nutrition.getCalories(), 'f', 1)));
        managerIngredientsTable_->setItem(row, 3, new QTableWidgetItem(QString::number(nutrition.getProteins(), 'f', 1)));
        managerIngredientsTable_->setItem(row, 4, new QTableWidgetItem(QString::number(nutrition.getFats(), 'f', 1)));
        managerIngredientsTable_->setItem(row, 5, new QTableWidgetItem(QString::number(nutrition.getCarbs(), 'f', 1)));

        auto* actions = makeRowActions();
        QAction* removeAction = actions->menu()->addAction("Remove ingredient");
        connect(removeAction, &QAction::triggered, this, [this, name]() { removeIngredient(name); });
        managerIngredientsTable_->setCellWidget(row, 6, wrapRowWidget(actions));
    }
    alignCells(managerIngredientsTable_);
}

void AppMainWindow::refreshManagerPeople() {
    if (!managerPeopleTable_)
        return;
    managerPeopleTable_->setRowCount(0);
    const auto& people = manager_.getPeople();
    for (size_t index = 0; index < people.getSize(); ++index) {
        const Person* person = people.get(index);
        if (!person)
            continue;
        const int row = managerPeopleTable_->rowCount();
        managerPeopleTable_->insertRow(row);
        managerPeopleTable_->setItem(row, 0, new QTableWidgetItem(q(person->getFullName())));
        managerPeopleTable_->setItem(row, 1, new QTableWidgetItem(q(person->getPhoneNumber())));
        managerPeopleTable_->setItem(row, 2, new QTableWidgetItem(q(person->getType())));
        QString additional;
        if (const auto* client = dynamic_cast<const Client*>(person))
            additional = QString("Loyalty points: %1").arg(client->getBonus());
        else if (const auto* employee = dynamic_cast<const Employee*>(person))
            additional = q(employee->getPosition()) + " • " + q(employee->getShift()) + " shift";
        managerPeopleTable_->setItem(row, 3, new QTableWidgetItem(additional));
    }
    alignCells(managerPeopleTable_);
}

void AppMainWindow::changeOrderStatus(int orderIndex, int statusValue) {
    try {
        const OrderStatus requestedStatus = static_cast<OrderStatus>(statusValue);
        const StatusChange change = manager_.changeOrderStatus(fileManager_, orderIndex, requestedStatus);
        if (!persist(q(change.logMessage), true))
            throw InvalidOperationException("Could not save the changes. The current in-memory status has been updated; retry saving before closing.");

        if (requestedStatus == OrderStatus::Served) {
            std::string receiptError;
            if (!fileManager_.saveReceipt(orderIndex, change.receiptText, receiptError))
                QMessageBox::warning(this, "Receipt not saved", "The receipt could not be saved to a file:\n" + q(receiptError));
        }

        refreshManagerDashboard();
        if (!currentCustomerPhone_.isEmpty())
            refreshCustomerProfile();
        if (requestedStatus == OrderStatus::Served)
            showReceipt(orderIndex);
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Order update error", QString::fromUtf8(error.what()));
    }
}

void AppMainWindow::addDiningTable() {
    bool numberOk = false;
    const int number = QInputDialog::getInt(this, "New table", "Table number:", 8, 1, 999, 1, &numberOk);
    if (!numberOk)
        return;
    bool capacityOk = false;
    const int capacity = QInputDialog::getInt(this, "Capacity", "Number of seats:", 4, 1, 20, 1, &capacityOk);
    if (!capacityOk)
        return;
    try {
        manager_.addTable(number, capacity);
        persist(QString("Added table #%1").arg(number), true);
        refreshManagerDashboard();
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Could not add table", QString::fromUtf8(error.what()));
    }
}

void AppMainWindow::removeDiningTable(int number) {
    if (QMessageBox::question(this, "Remove table",
        QString("Remove table #%1?").arg(number)) != QMessageBox::Yes)
        return;
    try {
        manager_.removeTable(number);
        persist(QString("Removed table #%1").arg(number), true);
        refreshManagerDashboard();
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Could not remove table", QString::fromUtf8(error.what()));
    }
}
void AppMainWindow::addIngredientFromAdmin()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Add ingredient");
    dialog.setMinimumWidth(380);

    auto* layout = new QFormLayout(&dialog);

    auto* nameEdit = new QLineEdit;
    auto* unitCombo = new QComboBox;
    unitCombo->addItem("Grams (g)", 0);
    unitCombo->addItem("Milliliters (ml)", 1);

    auto* calories = new QDoubleSpinBox;
    auto* protein = new QDoubleSpinBox;
    auto* fats = new QDoubleSpinBox;
    auto* carbs = new QDoubleSpinBox;

    for (auto* spin : { calories, protein, fats, carbs }) {
        spin->setRange(0, 10000);
        spin->setDecimals(1);
    }

    layout->addRow("Name:", nameEdit);
    layout->addRow("Unit:", unitCombo);
    layout->addRow("Calories per 100:", calories);
    layout->addRow("Protein per 100:", protein);
    layout->addRow("Fat per 100:", fats);
    layout->addRow("Carbs per 100:", carbs);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel
    );
    layout->addRow(buttons);

    connect(buttons, &QDialogButtonBox::accepted,
        &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected,
        &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString name = nameEdit->text().trimmed();

    if (name.isEmpty()) {
        QMessageBox::warning(this, "Invalid ingredient",
            "Ingredient name cannot be empty.");
        return;
    }

    try {
        const MeasureUnit unit =
            unitCombo->currentData().toInt() == 0
            ? MeasureUnit::gram
            : MeasureUnit::milliliter;

        manager_.addIngredient(
            name.toStdString(),
            unit,
            static_cast<float>(calories->value()),
            static_cast<float>(protein->value()),
            static_cast<float>(fats->value()),
            static_cast<float>(carbs->value())
        );

        if (!persist("Added ingredient: " + name))
            return;

        refreshManagerDashboard();

        QMessageBox::information(this, "Success",
            "Ingredient successfully added.");
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Could not add ingredient",
            QString::fromUtf8(error.what()));
    }
}

void AppMainWindow::removeMenuItem(const QString& name, bool seasonal)
{
    if (QMessageBox::question(
        this,
        "Remove menu item",
        QString("Remove '%1' from the menu?").arg(name)
    ) != QMessageBox::Yes)
        return;

    try {
        if (seasonal)
            manager_.removeFromSeasonalMenu(name.toStdString());
        else
            manager_.removeFromMainMenu(name.toStdString());

        if (!persist("Removed menu item: " + name))
            return;

        refreshManagerDashboard();
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Could not remove menu item",
            QString::fromUtf8(error.what()));
    }
}
void AppMainWindow::removeIngredient(const QString& name)
{
    if (QMessageBox::question(
        this,
        "Remove ingredient",
        QString("Are you sure you want to remove '%1'?").arg(name)
    ) != QMessageBox::Yes)
        return;

    try {
        manager_.removeIngredient(name.toStdString());

        if (!persist("Removed ingredient: " + name))
            return;

        refreshManagerDashboard();
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Cannot remove ingredient",
            QString::fromUtf8(error.what()));
    }
}
bool AppMainWindow::persist(const QString& action, bool generateReport) {
    const SaveReport report = fileManager_.saveAll(manager_, action.toStdString(), generateReport);
    if (!report.saved) {
        QMessageBox::critical(this, "Database save error", q(report.error));
        return false;
    }

    QStringList secondaryErrors;
    if (!report.logWarning.empty())
        secondaryErrors << QString("Activity log: %1").arg(q(report.logWarning));
    if (!report.reportWarning.empty())
        secondaryErrors << QString("Report: %1").arg(q(report.reportWarning));
    if (!secondaryErrors.isEmpty())
        QMessageBox::warning(this, "Data saved with warnings", secondaryErrors.join("\n"));
    return true;
}

void AppMainWindow::applyCustomerSession() {
    Client* client = nullptr;
    if (!currentCustomerPhone_.isEmpty()) {
        client = manager_.findClient(currentCustomerPhone_.toStdString());
        if (!client)
            currentCustomerPhone_.clear();
    }

    if (welcomeAccountButton_)
        welcomeAccountButton_->setText(client ? "MY ACCOUNT" : "SIGN IN / REGISTER");
    if (welcomeStatusLabel_)
        welcomeStatusLabel_->setText(client
            ? QString("SIGNED IN AS %1").arg(q(client->getFullName()).toUpper())
            : QString("SIGN IN OR CREATE AN ACCOUNT TO PLACE AN ORDER"));
    if (visitorLabel_)
        visitorLabel_->setText(client
            ? QString("Signed in as %1  •  %2").arg(q(client->getFullName()), currentCustomerPhone_)
            : QString());
    refreshCart();
}

void AppMainWindow::openCustomerAccount() {
    if (currentCustomerPhone_.isEmpty() && !showCustomerAuthDialog())
        return;
    if (!customerPage_) {
        customerPage_ = createCustomerPage();
        pages_->addWidget(customerPage_);
    }
    refreshCustomerProfile();
    pages_->setCurrentWidget(customerPage_);
}

bool AppMainWindow::showCustomerAuthDialog() {
    QDialog dialog(this);
    dialog.setObjectName("LoginDialog");
    dialog.setWindowTitle("Customer Account");
    dialog.setMinimumWidth(480);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(26, 24, 26, 24);
    layout->addWidget(heading("CUSTOMER ACCOUNT"));

    auto* tabs = new QTabWidget(&dialog);
    auto* signInPage = new QWidget(tabs);
    auto* signInForm = new QFormLayout(signInPage);
    auto* signInPhone = new QLineEdit;
    signInPhone->setPlaceholderText("+375291234567");
    signInPhone->setValidator(new QRegularExpressionValidator(QRegularExpression("\\+375[0-9]{0,9}"), signInPhone));
    auto* signInPassword = new QLineEdit;
    signInPassword->setEchoMode(QLineEdit::Password);
    signInPassword->setPlaceholderText("Password");
    signInForm->addRow("Phone number", signInPhone);
    signInForm->addRow("Password", signInPassword);
    auto* signInNote = new QLabel("Sign in to place orders and see your loyalty points and order history.");
    signInNote->setObjectName("HintText");
    signInNote->setWordWrap(true);
    signInForm->addRow(signInNote);
    auto* registerPage = new QWidget(tabs);
    auto* registerForm = new QFormLayout(registerPage);
    auto* firstName = new QLineEdit;
    auto* lastName = new QLineEdit;
    auto* middleName = new QLineEdit;
    auto* registerPhone = new QLineEdit;
    registerPhone->setPlaceholderText("+375291234567");
    registerPhone->setValidator(new QRegularExpressionValidator(QRegularExpression("\\+375[0-9]{0,9}"), registerPhone));
    auto* registerPassword = new QLineEdit;
    registerPassword->setEchoMode(QLineEdit::Password);
    registerPassword->setPlaceholderText("At least 8 characters");
    auto* confirmPassword = new QLineEdit;
    confirmPassword->setEchoMode(QLineEdit::Password);
    registerForm->addRow("First name", firstName);
    registerForm->addRow("Last name", lastName);
    registerForm->addRow("Middle name (optional)", middleName);
    registerForm->addRow("Phone number", registerPhone);
    registerForm->addRow("Password", registerPassword);
    registerForm->addRow("Confirm password", confirmPassword);
    auto* registerNote = new QLabel("A phone number used for an earlier order can be linked to a new account.");
    registerNote->setObjectName("HintText");
    registerNote->setWordWrap(true);
    registerForm->addRow(registerNote);
    tabs->addTab(signInPage, "Sign In");
    tabs->addTab(registerPage, "Create Account");
    layout->addWidget(tabs);
    auto* actionRow = new QHBoxLayout;
    auto* submitButton = actionButton("SIGN IN", true);
    auto* closeButton = actionButton("CLOSE");
    actionRow->addWidget(submitButton);
    actionRow->addWidget(closeButton);
    layout->addLayout(actionRow);

    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(tabs, &QTabWidget::currentChanged, this, [submitButton](int index) {
        submitButton->setText(index == 0 ? "SIGN IN" : "CREATE ACCOUNT");
        });

    auto showResult = [&dialog](const ActionResult& result) {
        if (result.critical)
            QMessageBox::critical(&dialog, q(result.title), q(result.message));
        else
            QMessageBox::warning(&dialog, q(result.title), q(result.message));
        };

    connect(submitButton, &QPushButton::clicked, this, [this, &dialog, tabs, showResult,
        signInPhone, signInPassword, firstName, lastName, middleName, registerPhone,
        registerPassword, confirmPassword]() {
            if (tabs->currentIndex() == 0) {
                const QString phone = signInPhone->text().trimmed();
                const ActionResult result = manager_.signInCustomer(fileManager_, phone.toStdString(), signInPassword->text().toStdString());
                if (!result.ok) {
                    showResult(result);
                    return;
                }
                currentCustomerPhone_ = phone;
                applyCustomerSession();
                dialog.accept();
                return;
            }

            const QString phone = registerPhone->text().trimmed();
            const ActionResult result = manager_.registerCustomer(fileManager_,
                firstName->text().trimmed().toStdString(), lastName->text().trimmed().toStdString(),
                middleName->text().trimmed().toStdString(), phone.toStdString(),
                registerPassword->text().toStdString(), confirmPassword->text().toStdString());
            if (!result.ok) {
                showResult(result);
                return;
            }
            if (!result.warning.empty())
                QMessageBox::warning(&dialog, "Activity log warning", q(result.warning));

            currentCustomerPhone_ = phone;
            applyCustomerSession();
            dialog.accept();
        });

    return dialog.exec() == QDialog::Accepted && !currentCustomerPhone_.isEmpty();
}

QWidget* AppMainWindow::createCustomerPage() {
    auto* page = new QWidget;
    page->setObjectName("CustomerAccountPage");
    auto* root = new QVBoxLayout(page);
    root->setContentsMargins(28, 24, 28, 24);
    root->setSpacing(16);

    auto* header = new QHBoxLayout;
    auto* backButton = actionButton("←  HOME");
    connect(backButton, &QPushButton::clicked, this, [this]() { returnToWelcome(); });
    header->addWidget(backButton);
    header->addStretch();
    header->addWidget(heading("MY ARCANUM ACCOUNT"));
    header->addStretch();
    auto* logoutButton = actionButton("SIGN OUT");
    connect(logoutButton, &QPushButton::clicked, this, [this]() {
        currentCustomerPhone_.clear();
        cart_.clear();
        applyCustomerSession();
        pages_->setCurrentWidget(welcomePage_);
        });
    header->addWidget(logoutButton);
    root->addLayout(header);
    auto* summaryPanel = makePanel("Panel");
    auto* summaryLayout = new QVBoxLayout(summaryPanel);
    summaryLayout->setContentsMargins(24, 20, 24, 20);
    customerNameLabel_ = new QLabel;
    customerNameLabel_->setObjectName("CustomerInfoCard");

    customerBonusLabel_ = new QLabel;
    customerBonusLabel_->setObjectName("CustomerInfoCard");
    auto* bonusNote = new QLabel("Earn 1 point for every full BYN paid after the order is served. Redeem points at checkout: 100 points = 1 BYN discount.");
    bonusNote->setObjectName("HintText");
    bonusNote->setWordWrap(true);
    summaryLayout->addWidget(customerNameLabel_);
    summaryLayout->addWidget(customerBonusLabel_);
    summaryLayout->addWidget(bonusNote);
    root->addWidget(summaryPanel);
    root->addWidget(heading("MY ORDER HISTORY"));
    customerOrdersTable_ = new QTableWidget(0, 11);
    customerOrdersTable_->setHorizontalHeaderLabels({ "Order #", "Items", "Guests", "Table", "Status", "Subtotal", "Discount", "Points used", "Points earned", "Amount due", "" });
    configureTable(customerOrdersTable_);
    configureColumns(customerOrdersTable_, 1, { 0, 2, 3 }, { 5, 6, 7, 8, 9 });
    configureActionColumn(customerOrdersTable_);
    root->addWidget(customerOrdersTable_, 1);
    return page;
}

void AppMainWindow::refreshCustomerProfile() {
    if (!customerNameLabel_ || !customerBonusLabel_ || !customerOrdersTable_ || currentCustomerPhone_.isEmpty())
        return;
    auto* client = manager_.findClient(currentCustomerPhone_.toStdString());
    if (!client) {
        currentCustomerPhone_.clear();
        pages_->setCurrentWidget(welcomePage_);
        return;
    }

    customerNameLabel_->setText(QString("WELCOME, %1").arg(QString::fromStdString(client->getFullName())));
    customerBonusLabel_->setText(QString("LOYALTY BALANCE: %1 POINTS  •  %2 DISCOUNT VALUE")
        .arg(client->getBonus()).arg(money(LoyaltyPolicy::calculateDiscount(client->getBonus()))));
    customerOrdersTable_->setRowCount(0);

    const auto& orders = manager_.getOrders();
    for (const int index : manager_.getClientOrderIndices(currentCustomerPhone_.toStdString())) {
        const Order& order = orders[static_cast<std::size_t>(index)];
        const int row = customerOrdersTable_->rowCount();
        customerOrdersTable_->insertRow(row);
        customerOrdersTable_->setItem(row, 0, new QTableWidgetItem(QString::number(row + 1)));
        QStringList itemNames;
        for (const OrderItem& item : order.getItems())
            itemNames << QString("%1 × %2").arg(item.amount).arg(q(item.name));
        customerOrdersTable_->setItem(row, 1, new QTableWidgetItem(itemNames.join("; ")));
        customerOrdersTable_->setItem(row, 2, new QTableWidgetItem(QString::number(order.getGuestCount())));
        customerOrdersTable_->setItem(row, 3, new QTableWidgetItem(order.hasAssignedTable() ? QString::number(order.getTableNumber()) : "—"));
        customerOrdersTable_->setItem(row, 4, new QTableWidgetItem(orderStatusText(order.getStatus())));
        customerOrdersTable_->setItem(row, 5, new QTableWidgetItem(money(order.calculateTotal())));
        customerOrdersTable_->setItem(row, 6, new QTableWidgetItem(money(order.getLoyaltyDiscount())));
        customerOrdersTable_->setItem(row, 7, new QTableWidgetItem(QString::number(order.getRedeemedBonusPoints())));
        customerOrdersTable_->setItem(row, 8, new QTableWidgetItem(QString::number(order.getEarnedPoints())));
        customerOrdersTable_->setItem(row, 9, new QTableWidgetItem(money(order.calculatePayableTotal())));
        if (order.getStatus() == OrderStatus::Served) {
            auto* receiptButton = new QPushButton("Receipt");
            receiptButton->setObjectName("RowButton");
            receiptButton->setCursor(Qt::PointingHandCursor);
            connect(receiptButton, &QPushButton::clicked, this, [this, index]() { showReceipt(index); });
            customerOrdersTable_->setCellWidget(row, 10, wrapRowWidget(receiptButton));
        }
    }
    alignCells(customerOrdersTable_);
}

void AppMainWindow::openNutritionAdvisor() {
    QDialog dialog(this);
    dialog.setObjectName("NutritionAdvisorDialog");
    dialog.setWindowTitle("Personal Nutrition Match");
    dialog.setMinimumSize(820, 680);
    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(12);
    root->addWidget(heading("BUILD A MEAL THAT FITS YOUR GOALS"));
    auto* intro = new QLabel("Choose a quick goal or set your own limits. Limits apply to the whole selection and are calculated from the recipe ingredients in the restaurant database.");
    intro->setObjectName("HintText");
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto* presetRow = new QHBoxLayout;
    presetRow->setSpacing(10);
    auto* presetCaption = new QLabel("QUICK GOALS");
    presetCaption->setObjectName("HintText");
    presetRow->addWidget(presetCaption);
    presetRow->addStretch();
    root->addLayout(presetRow);

    auto* criteriaPanel = makePanel("Panel");
    auto* criteria = new QGridLayout(criteriaPanel);
    criteria->setContentsMargins(16, 14, 16, 14);
    auto makeNutritionInput = [](const QString& suffix, double maximum) {
        auto* input = new QDoubleSpinBox;
        input->setRange(0.0, maximum);
        input->setDecimals(1);
        input->setSingleStep(10.0);
        input->setValue(0.0);
        input->setSpecialValueText("No limit");
        input->setSuffix(suffix);
        return input;
        };
    auto* maxCalories = makeNutritionInput(" kcal", 5000.0);
    auto* minProtein = makeNutritionInput(" g", 500.0);
    auto* maxFats = makeNutritionInput(" g", 500.0);
    auto* maxCarbs = makeNutritionInput(" g", 1000.0);
    auto makeNutritionLabel = [](const QString& text) {
        auto* label = new QLabel(text);
        label->setObjectName("NutritionFieldLabel");
        label->setMinimumHeight(34);
        label->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
        return label;
        };

    criteria->addWidget(makeNutritionLabel("Maximum calories"), 0, 0);
    criteria->addWidget(maxCalories, 0, 1);
    criteria->addWidget(makeNutritionLabel("Minimum protein"), 0, 2);
    criteria->addWidget(minProtein, 0, 3);

    criteria->addWidget(makeNutritionLabel("Maximum fat"), 1, 0);
    criteria->addWidget(maxFats, 1, 1);
    criteria->addWidget(makeNutritionLabel("Maximum carbohydrates"), 1, 2);
    criteria->addWidget(maxCarbs, 1, 3);

    QStringList excludedNames;
    auto* excludedSummary = new QLabel;
    excludedSummary->setObjectName("NutritionExcludedSummary");
    excludedSummary->setWordWrap(true);
    auto* chooseExcludedButton = actionButton("CHOOSE INGREDIENTS");
    chooseExcludedButton->setMinimumHeight(38);
    criteria->addWidget(makeNutritionLabel("Exclude ingredients"), 2, 0);
    criteria->addWidget(excludedSummary, 2, 1, 1, 2);
    criteria->addWidget(chooseExcludedButton, 2, 3);
    root->addWidget(criteriaPanel);

    auto refreshExcludedSummary = [&excludedNames, excludedSummary]() {
        if (excludedNames.isEmpty()) {
            excludedSummary->setText("Nothing excluded");
            return;
        }
        QString text = excludedNames.mid(0, 4).join(", ");
        if (excludedNames.size() > 4)
            text += QString("  +%1 more").arg(excludedNames.size() - 4);
        excludedSummary->setText(text);
        };
    refreshExcludedSummary();

    for (const NutritionPreset& preset : NutritionRequest::getPresets()) {
        auto* presetButton = actionButton(q(preset.title));
        presetButton->setMinimumHeight(38);
        presetButton->setToolTip(q(preset.hint));
        connect(presetButton, &QPushButton::clicked, this, [this, preset, maxCalories, minProtein, maxFats, maxCarbs, &excludedNames, refreshExcludedSummary]() {
            maxCalories->setValue(preset.maxCalories);
            minProtein->setValue(preset.minProteins);
            maxFats->setValue(preset.maxFats);
            maxCarbs->setValue(preset.maxCarbs);
            excludedNames.clear();
            if (preset.vegan)
                for (const std::string& name : manager_.findExistingIngredientNames(NutritionRequest::getVeganExcludedNames()))
                    excludedNames << q(name);
            refreshExcludedSummary();
            });
        presetRow->insertWidget(presetRow->count() - 1, presetButton);
    }
    auto* clearButton = actionButton("CLEAR");
    clearButton->setMinimumHeight(38);
    connect(clearButton, &QPushButton::clicked, this, [maxCalories, minProtein, maxFats, maxCarbs, &excludedNames, refreshExcludedSummary]() {
        for (auto* input : { maxCalories, minProtein, maxFats, maxCarbs })
            input->setValue(0.0);
        excludedNames.clear();
        refreshExcludedSummary();
        });
    presetRow->insertWidget(presetRow->count() - 1, clearButton);
    connect(chooseExcludedButton, &QPushButton::clicked, this, [this, &dialog, &excludedNames, refreshExcludedSummary]() {
        if (chooseExcludedIngredients(&dialog, excludedNames))
            refreshExcludedSummary();
        });

    auto* searchRow = new QHBoxLayout;
    auto* findSetsButton = actionButton("FIND MEAL COMBINATIONS", true);
    auto* findDishesButton = actionButton("FIND INDIVIDUAL DISHES");
    searchRow->addWidget(findSetsButton);
    searchRow->addWidget(findDishesButton);
    searchRow->addStretch();
    root->addLayout(searchRow);

    auto* resultTabs = new QTabWidget;
    auto* setsList = new QListWidget;
    auto* dishesList = new QListWidget;

    setsList->setWordWrap(true);
    dishesList->setWordWrap(true);
    setsList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    dishesList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setsList->setObjectName("NutritionResults");
    dishesList->setObjectName("NutritionResults");
    resultTabs->addTab(setsList, "Meal combinations (2–3 items)");
    resultTabs->addTab(dishesList, "Individual menu items");
    root->addWidget(resultTabs, 1);

    auto* footer = new QHBoxLayout;
    auto* addButton = actionButton("ADD SELECTED TO BASKET", true);
    auto* closeButton = actionButton("CLOSE");
    footer->addStretch();
    footer->addWidget(addButton);
    footer->addWidget(closeButton);
    root->addLayout(footer);

    std::vector<OrderRecommendation> setRecommendations;
    std::vector<Recommendation> dishRecommendations;

    auto buildRequest = [maxCalories, minProtein, maxFats, maxCarbs, &excludedNames]() {
        std::vector<std::string> excluded;
        for (const QString& name : excludedNames)
            excluded.push_back(name.toStdString());
        return NutritionRequest::fromLimits(static_cast<float>(maxCalories->value()), static_cast<float>(minProtein->value()),
            static_cast<float>(maxFats->value()), static_cast<float>(maxCarbs->value()), excluded);
        };

    connect(findSetsButton, &QPushButton::clicked, this, [this, &dialog, &setRecommendations, setsList, resultTabs, buildRequest]() {
        try {
            const NutritionRequest request = buildRequest();
            if (!request.hasCriteria()) {
                QMessageBox::information(&dialog, "Set nutrition goals", "Enter at least one nutrition limit or an ingredient to exclude.");
                return;
            }
            setRecommendations = manager_.recommendMealCombinations(request);
            setsList->clear();
            if (setRecommendations.empty()) {
                setsList->addItem("No meal combinations match these limits. Try relaxing one or more criteria.");
            }
            for (std::size_t i = 0; i < setRecommendations.size(); ++i) {
                const OrderRecommendation& recommendation = setRecommendations[i];
                const NutritionValue& nutrition = recommendation.getTotalNutrition();
                QStringList names;
                for (const OrderSelection& selection : recommendation.getItems())
                    names << q(selection.object->getTitle());
                const QString summary = QString("MATCH %1  |  %2  |  %3 kcal  |  P %4 g  •  F %5 g  •  C %6 g  |  %7  |  %8% match")
                    .arg(i + 1).arg(names.join(" + "))
                    .arg(nutrition.getCalories(), 0, 'f', 1)
                    .arg(nutrition.getProteins(), 0, 'f', 1)
                    .arg(nutrition.getFats(), 0, 'f', 1)
                    .arg(nutrition.getCarbs(), 0, 'f', 1)
                    .arg(money(recommendation.getTotalPrice()))
                    .arg(recommendation.getScore(), 0, 'f', 0);
                auto* item = new QListWidgetItem(summary, setsList);
                item->setData(Qt::UserRole, static_cast<int>(i));
                item->setToolTip(q(recommendation.getExplanation()));
            }
            resultTabs->setCurrentWidget(setsList);
        }
        catch (const std::exception& error) {
            QMessageBox::critical(&dialog, "Nutrition search error", QString::fromUtf8(error.what()));
        }
        });

    connect(findDishesButton, &QPushButton::clicked, this, [this, &dialog, &dishRecommendations, dishesList, resultTabs, buildRequest]() {
        try {
            const NutritionRequest request = buildRequest();
            if (!request.hasCriteria()) {
                QMessageBox::information(&dialog, "Set nutrition goals", "Enter at least one nutrition limit or an ingredient to exclude.");
                return;
            }
            dishRecommendations = manager_.recommendDishes(request);
            dishesList->clear();
            if (dishRecommendations.empty()) {
                dishesList->addItem("No individual menu items match these limits. Try relaxing one or more criteria.");
            }
            for (std::size_t i = 0; i < dishRecommendations.size(); ++i) {
                const Recommendation& recommendation = dishRecommendations[i];
                const NutritionValue& nutrition = recommendation.getNutrition();
                const MenuObject* object = recommendation.getMenuObject();
                const QString summary = QString("%1  |  %2 kcal  |  P %3 g  •  F %4 g  •  C %5 g  |  %6  |  %7% match")
                    .arg(q(object->getTitle()))
                    .arg(nutrition.getCalories(), 0, 'f', 1)
                    .arg(nutrition.getProteins(), 0, 'f', 1)
                    .arg(nutrition.getFats(), 0, 'f', 1)
                    .arg(nutrition.getCarbs(), 0, 'f', 1)
                    .arg(money(object->getPrice()))
                    .arg(recommendation.getScore(), 0, 'f', 0);
                auto* item = new QListWidgetItem(summary, dishesList);
                item->setData(Qt::UserRole, static_cast<int>(i));
                item->setToolTip(q(recommendation.getExplanation()));
            }
            resultTabs->setCurrentWidget(dishesList);
        }
        catch (const std::exception& error) {
            QMessageBox::critical(&dialog, "Nutrition search error", QString::fromUtf8(error.what()));
        }
        });

    connect(addButton, &QPushButton::clicked, this, [this, &dialog, resultTabs, setsList, dishesList, &setRecommendations, &dishRecommendations]() {
        if (resultTabs->currentWidget() == setsList) {
            QListWidgetItem* selected = setsList->currentItem();
            if (!selected || setRecommendations.empty()) {
                QMessageBox::information(&dialog, "Select a match", "Choose a meal combination first.");
                return;
            }
            const int index = selected->data(Qt::UserRole).toInt();
            if (index < 0 || static_cast<std::size_t>(index) >= setRecommendations.size()) return;
            for (const OrderSelection& selection : setRecommendations[static_cast<std::size_t>(index)].getItems())
                addToCart(selection.object, selection.amount);
        }
        else {
            QListWidgetItem* selected = dishesList->currentItem();
            if (!selected || dishRecommendations.empty()) {
                QMessageBox::information(&dialog, "Select a dish", "Choose an individual dish first.");
                return;
            }
            const int index = selected->data(Qt::UserRole).toInt();
            if (index < 0 || static_cast<std::size_t>(index) >= dishRecommendations.size()) return;
            addToCart(dishRecommendations[static_cast<std::size_t>(index)].getMenuObject(), 1);
        }
        refreshCart();
        dialog.accept();
        });
    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    dialog.exec();
}

bool AppMainWindow::chooseExcludedIngredients(QWidget* parent, QStringList& selectedNames) {
    QDialog dialog(parent);
    dialog.setObjectName("IngredientPickerDialog");
    dialog.setWindowTitle("Exclude Ingredients");
    dialog.setMinimumSize(540, 600);
    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(12);
    root->addWidget(heading("EXCLUDE INGREDIENTS"));
    auto* intro = new QLabel("Click an ingredient to exclude it, click again to undo. Dishes containing any selected ingredient will not be suggested.");
    intro->setObjectName("HintText");
    intro->setWordWrap(true);
    root->addWidget(intro);

    auto* search = new QLineEdit;
    search->setPlaceholderText("Search ingredient");
    search->setClearButtonEnabled(true);
    root->addWidget(search);

    auto* groupRow = new QHBoxLayout;
    groupRow->setSpacing(10);
    auto* groupCaption = new QLabel("QUICK SELECT");
    groupCaption->setObjectName("HintText");
    groupRow->addWidget(groupCaption);
    groupRow->addStretch();
    root->addLayout(groupRow);

    auto* list = new QListWidget;
    list->setSelectionMode(QAbstractItemView::MultiSelection);
    for (const Ingredient& ingredient : manager_.getCatalog().getAll())
        new QListWidgetItem(q(ingredient.getName()), list);
    for (int row = 0; row < list->count(); ++row)
        list->item(row)->setSizeHint(QSize(0, 40));
    list->sortItems();
    for (int row = 0; row < list->count(); ++row)
        if (selectedNames.contains(list->item(row)->text(), Qt::CaseInsensitive))
            list->item(row)->setSelected(true);
    root->addWidget(list, 1);

    for (const IngredientGroup& group : NutritionRequest::getIngredientGroups()) {
        auto* groupButton = actionButton(q(group.title).toUpper());
        groupButton->setMinimumHeight(34);
        QStringList groupNames;
        for (const std::string& name : group.names)
            groupNames << q(name);
        connect(groupButton, &QPushButton::clicked, &dialog, [list, groupNames]() {
            for (int row = 0; row < list->count(); ++row)
                if (groupNames.contains(list->item(row)->text(), Qt::CaseInsensitive))
                    list->item(row)->setSelected(true);
            });
        groupRow->insertWidget(groupRow->count() - 1, groupButton);
    }

    connect(search, &QLineEdit::textChanged, &dialog, [list](const QString& text) {
        for (int row = 0; row < list->count(); ++row)
            list->item(row)->setHidden(!list->item(row)->text().contains(text.trimmed(), Qt::CaseInsensitive));
        });

    auto* footer = new QHBoxLayout;
    auto* counter = new QLabel;
    counter->setObjectName("HintText");
    auto updateCounter = [list, counter]() {
        counter->setText(QString("%1 selected").arg(list->selectedItems().size()));
        };
    updateCounter();
    connect(list, &QListWidget::itemSelectionChanged, &dialog, updateCounter);
    auto* resetButton = actionButton("CLEAR ALL");
    auto* applyButton = actionButton("APPLY", true);
    auto* cancelButton = actionButton("CANCEL");
    connect(resetButton, &QPushButton::clicked, list, &QListWidget::clearSelection);
    connect(applyButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    footer->addWidget(counter);
    footer->addStretch();
    footer->addWidget(resetButton);
    footer->addWidget(applyButton);
    footer->addWidget(cancelButton);
    root->addLayout(footer);

    if (dialog.exec() != QDialog::Accepted)
        return false;

    selectedNames.clear();
    for (QListWidgetItem* item : list->selectedItems())
        selectedNames << item->text();
    selectedNames.sort(Qt::CaseInsensitive);
    return true;
}

void AppMainWindow::showReceipt(int orderIndex) {
    QString text;
    try {
        text = q(manager_.getReceiptText(fileManager_, orderIndex));
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Receipt error", QString::fromUtf8(error.what()));
        return;
    }

    QDialog dialog(this);
    dialog.setObjectName("ReceiptDialog");
    dialog.setWindowTitle(QString("Receipt — Order #%1").arg(orderIndex + 1));
    dialog.setMinimumWidth(480);
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(26, 24, 26, 22);
    layout->setSpacing(12);
    auto* receiptTitle = heading(QString("RECEIPT #%1").arg(orderIndex + 1, 4, 10, QChar('0')));
    receiptTitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(receiptTitle);

    auto* view = new QTextBrowser;
    view->setObjectName("ReceiptView");
    view->setPlainText(text);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->ensurePolished();
    const QFontMetrics receiptMetrics(view->font());
    view->setFixedWidth(receiptMetrics.horizontalAdvance(QString(40, '0')) + 60);
    view->setFixedHeight(receiptMetrics.lineSpacing() * (text.count(QChar(0x0A)) + 1) + 24);
    layout->addWidget(view, 1, Qt::AlignHCenter);

    auto* closeButton = actionButton("CLOSE", true);
    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(closeButton);
    dialog.exec();
}

void AppMainWindow::returnToWelcome() {
    pages_->setCurrentWidget(welcomePage_);
}

void AppMainWindow::closeEvent(QCloseEvent* event) {
    const SaveReport report = fileManager_.saveAll(manager_, "Application closed", true);
    if (!report.saved) {
        const auto answer = QMessageBox::warning(this, "Database save error",
            QString("The restaurant database could not be saved:\n%1\n\nClose the application anyway?")
            .arg(q(report.error)),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (answer == QMessageBox::No) {
            event->ignore();
            return;
        }
        event->accept();
        return;
    }

    if (!report.logWarning.empty())
        QMessageBox::warning(this, "Activity log warning", q(report.logWarning));
    if (!report.reportWarning.empty())
        QMessageBox::warning(this, "Report warning", q(report.reportWarning));
    event->accept();
}
void AppMainWindow::addMenuItemFromAdmin(bool seasonal)
{
    QDialog dialog(this);
    dialog.setWindowTitle("Add menu item");
    dialog.setMinimumWidth(440);

    auto* layout = new QFormLayout(&dialog);

    auto* titleEdit = new QLineEdit;
    auto* categoryEdit = new QLineEdit;

    auto* typeCombo = new QComboBox;
    typeCombo->addItems({ "Dish", "Drink" });

    auto* priceSpin = new QDoubleSpinBox;
    priceSpin->setRange(0.01, 100000);
    priceSpin->setDecimals(2);
    priceSpin->setSuffix(" BYN");

    auto* portionsSpin = new QSpinBox;
    portionsSpin->setRange(1, 1000);
    portionsSpin->setValue(1);

    auto* extra1 = new QSpinBox;
    auto* extra2 = new QSpinBox;

    extra1->setRange(1, 10000);
    extra2->setRange(0, 10000);

    auto* coldCheck = new QCheckBox("Cold drink");
    coldCheck->setChecked(true);

    auto* ingredientList = new QListWidget;
    ingredientList->setSelectionMode(
        QAbstractItemView::MultiSelection
    );

    for (const Ingredient& ingredient : manager_.getCatalog().getAll()) {
        ingredientList->addItem(q(ingredient.getName()));
    }

    layout->addRow("Name:", titleEdit);
    layout->addRow("Category:", categoryEdit);
    layout->addRow("Type:", typeCombo);
    layout->addRow("Price:", priceSpin);
    layout->addRow("Portions:", portionsSpin);
    layout->addRow("Ingredients (select multiple):", ingredientList);

    layout->addRow("Weight (g) / Volume (ml):", extra1);
    layout->addRow("Cooking time (min):", extra2);
    layout->addRow("", coldCheck);

    auto updateFields = [typeCombo, extra1, extra2, coldCheck]() {
        const bool isDish = typeCombo->currentText() == "Dish";

        extra1->setValue(isDish ? 300 : 250);
        extra2->setEnabled(isDish);
        coldCheck->setEnabled(!isDish);
        };

    connect(typeCombo, &QComboBox::currentTextChanged,
        &dialog, [updateFields]() {
            updateFields();
        });

    updateFields();

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel
    );

    layout->addRow(buttons);

    connect(buttons, &QDialogButtonBox::accepted,
        &dialog, &QDialog::accept);

    connect(buttons, &QDialogButtonBox::rejected,
        &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString title = titleEdit->text().trimmed();
    const QString category = categoryEdit->text().trimmed();

    if (title.isEmpty() || category.isEmpty()) {
        QMessageBox::warning(this, "Missing information",
            "Enter the name and category.");
        return;
    }

    const auto selected = ingredientList->selectedItems();

    if (selected.isEmpty()) {
        QMessageBox::warning(this, "Missing recipe",
            "Select at least one ingredient.");
        return;
    }

    try {
        std::vector<RecipeLine> recipeLines;

        for (QListWidgetItem* item : selected) {
            bool amountOk = false;

            const double amount = QInputDialog::getDouble(
                this,
                "Recipe ingredient",
                QString("Amount of %1 (g/ml):").arg(item->text()),
                100.0,
                0.01,
                100000.0,
                2,
                &amountOk
            );

            if (!amountOk)
                return;

            recipeLines.push_back({ item->text().toStdString(), static_cast<float>(amount) });
        }

        manager_.addMenuItem(
            seasonal,
            typeCombo->currentText() == "Dish",
            title.toStdString(),
            category.toStdString(),
            static_cast<float>(priceSpin->value()),
            portionsSpin->value(),
            recipeLines,
            extra1->value(),
            extra2->value(),
            coldCheck->isChecked()
        );

        if (!persist("Added menu item: " + title)) {
            return;
        }

        refreshManagerDashboard();

        QMessageBox::information(this, "Success",
            "Menu item successfully added.");
    }
    catch (const std::exception& error) {
        QMessageBox::critical(this, "Could not add menu item",
            QString::fromUtf8(error.what()));
    }
}