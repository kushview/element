// Copyright 2023 Kushview, LLC <info@kushview.net>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ElementApp.h"
#include <element/session.hpp>

namespace element {
class SessionDocument : public FileBasedDocument,
                        public ChangeListener
{
public:
    SessionDocument (SessionPtr);
    ~SessionDocument();

    String getDocumentTitle() override;
    Result loadDocument (const File& file) override;
    Result saveDocument (const File& file) override;
    File getLastDocumentOpened() override;
    void setLastDocumentOpened (const File& file) override;
    File getSuggestedSaveAsFile (const File&) override
    {
        return getFile().getNonexistentSibling (true);
    }

    /** Sets whether saving also names the session after its file, as in "Save As".

        @param shouldName If true, each successful save changes the session's name
    */
    void setNamesSessionAfterFile (bool shouldName) { namesSessionAfterFile = shouldName; }

    void changeListenerCallback (ChangeBroadcaster*) override;

private:
    SessionPtr session;
    File lastSession;
    bool namesSessionAfterFile = false;
    friend class Session;
    void onSessionChanged();
};
} // namespace element
