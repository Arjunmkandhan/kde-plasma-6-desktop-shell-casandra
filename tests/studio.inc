// Runs within ui-test's disposable XDG tree, with no live buses or user services.
static int studioChecks(Host &host, QQuickView *bar, const QString &dir) {
    REQUIRE(host.action("widgets.open") == "opened");
    auto view = findView("Settings");
    REQUIRE(view);
    REQUIRE(view->rootObject()->property("mirrored").toBool() == QGuiApplication::isRightToLeft());
    auto get = [&](QString name) { return visualItem(view->rootObject(), name); };
    auto press = [&](QString name) {
        auto button = get(name);
        if (!button || !button->isVisible() || !button->isEnabled())
            return false;
        button->forceActiveFocus();
        QTest::keyClick(view, Qt::Key_Space);
        QCoreApplication::processEvents();
        return true;
    };
    QTest::qWait(180);
    REQUIRE(get("layout-grid"));
    REQUIRE(press("template-clock"));
    REQUIRE(press("install-widget"));
    REQUIRE(press("place-widget.clock"));
    REQUIRE(press("adjust-1"));
    REQUIRE(press("adjust-4"));
    REQUIRE(press("transfer-layout"));
    REQUIRE(press("export-layout"));
    auto json = get("layout-document");
    REQUIRE(json && json->property("text").toString().contains("widget.clock"));
    REQUIRE(!json->property("text").toString().contains("permissions"));
    auto name = get("layout-name");
    REQUIRE(name);
    name->setProperty("text", "Portable");
    REQUIRE(press("import-layout"));
    REQUIRE(press("transfer-layout"));
    auto cfg = host.state()["config"].toMap();
    auto studio = cfg["studio"].toMap();
    auto items = studio["layouts"].toList().first().toMap()["items"].toList();
    REQUIRE(items.size() == 1);
    REQUIRE(studio["packages"].toList().size() == 1);
    REQUIRE(studio["layouts"].toList().size() == 7);
    REQUIRE(studio["layouts"].toList().last().toMap()["items"] == items);
    REQUIRE(studio["selected"] == "Work");
    auto tile = items.first().toMap();
    REQUIRE(tile["x"] == 1 && tile["w"] == 9);
    tile["manifest"] = studio["packages"].toList().first().toMap()["manifest"];
    QVariantList cards;
    for (int n = 0; n < 30; n++) {
        tile["x"] = n % 6 * 4;
        tile["y"] = n / 6 * 3;
        tile["w"] = 4;
        tile["h"] = 3;
        tile["area"] = Studio::cell({1200, 800}, tile);
        cards << tile;
    }
    QQuickView layer(bar->engine(), nullptr);
    layer.setInitialProperties({{"cards", cards}, {"origin", QPoint(0, 0)}});
    layer.setResizeMode(QQuickView::SizeRootObjectToView);
    layer.resize(1200, 800);
    layer.setSource(QUrl("qrc:/DesktopBoard.qml"));
    REQUIRE(layer.rootObject());
    layer.show();
    QTest::qWait(100);
    REQUIRE(layer.rootObject()->childItems().size() >= 30);
    if (!dir.isEmpty())
        REQUIRE(layer.grabWindow().save(dir + "/board.png"));
    layer.hide();
    for (int n = 0; n < 20; n++) {
        double factor = 1 + n * 0.05;
        QSize size(qRound(1920 / factor), qRound(1080 / factor));
        for (auto entry : cards)
            REQUIRE(QRect(QPoint(0, 0), size).contains(Studio::cell(size, entry.toMap())));
    }
    view->requestActivate();
    host.section("desktop widgets");
    QTest::qWait(80);
    if (!dir.isEmpty())
        REQUIRE(view->grabWindow().save(dir + "/studio.png"));
    REQUIRE(host.action("providers.open") == "opened");
    REQUIRE(press("provider-math"));
    REQUIRE(press("provider-developer"));
    cfg = host.state()["config"].toMap();
    auto design = cfg["design"].toMap();
    design["text_size"] = 18;
    cfg["design"] = design;
    cfg["theme"] = "contrast";
    cfg["reduced_motion"] = true;
    host.preview(cfg);
    REQUIRE(host.reducedMotion());
    view->resize(390, 520);
    QTest::qWait(80);
    if (!dir.isEmpty())
        REQUIRE(view->grabWindow().save(dir + "/providers.png"));
    QTest::keyClick(view, Qt::Key_F, Qt::ControlModifier);
    QQuickItem *last = view->activeFocusItem();
    for (int n = 0; n < 100; n++) {
        QTest::keyClick(view, Qt::Key_Tab);
        auto item = view->activeFocusItem();
        REQUIRE(item && item != last && item->isVisible() && item->isEnabled());
        last = item;
    }
    host.save();
    REQUIRE(QTest::qWaitFor([&] { return !host.saving() && !host.state()["dirty"].toBool(); }));
    host.closeSettings();
    QTest::qWait(80);
    host.chooseLayout("Study");
    REQUIRE(QTest::qWaitFor([&] { return !host.saving() && host.studio()->profile() == "Study"; }));
    host.chooseLayout("Work");
    REQUIRE(QTest::qWaitFor([&] { return !host.saving() && host.studio()->profile() == "Work"; }));
    REQUIRE(host.state()["config"].toMap()["studio"].toMap()["layouts"].toList().first().toMap()["items"] ==
            items);
    REQUIRE(host.action("dashboard.toggle") == "opened");
    QTest::qWait(70);
    host.dashboard()->dismiss();
    REQUIRE(host.action("launcher.toggle") == "opened");
    auto drawer = findView("Dashboard");
    REQUIRE(drawer);
    auto input = visualItem(drawer->rootObject(), "launch-query");
    REQUIRE(input);
    input->setProperty("text", "=2+2");
    REQUIRE(QTest::qWaitFor([&] { return !host.studio()->result()["rows"].toList().isEmpty(); }));
    REQUIRE(host.studio()->result()["rows"].toList().first().toMap()["target"] == "4");
    for (int i = 0; i < 100; i++)
        input->setProperty("text", "=" + QString::number(i));
    input->setProperty("text", "=7*(5-2)");
    REQUIRE(QTest::qWaitFor([&] { return !host.studio()->result()["rows"].toList().isEmpty(); }));
    REQUIRE(host.studio()->result()["rows"].toList().first().toMap()["target"] == "21");
    input->setProperty("text", "=121");
    host.dashboard()->dismiss();
    QTest::qWait(100);
    REQUIRE(host.studio()->result().isEmpty());
    qInfo()
        << "Studio checks passed: 30 tiles, 20 scale factors, 100 focus moves and 100 superseded queries";
    return 0;
}
