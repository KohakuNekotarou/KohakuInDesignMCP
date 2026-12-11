//! What a plug-in does when it provides a service, in plain English, for the services that are seen most and say the most
//! (app.kesPlugInDetails, 2026-11-25). Keyed by the service's name in service_names.rs (a test holds each name to that table);
//! a service not here is said by its name alone.

#[rustfmt::skip]
pub(crate) static SERVICE_WORDS: &[(&str, &str)] = &[
    ("kActionRegisterService", "adds menu items"),
    ("kTrackerRegisterService", "adds tools or what the mouse does"),
    ("kConversionService", "converts documents made by older versions"),
    ("kPhase2ConversionSignalResponderService", "converts documents made by older versions"),
    ("kErrorStringService", "adds error messages"),
    ("kLinkInfoService", "describes links in the Links panel"),
    ("kDuringNewDocSignalResponderService", "works when a document is made"),
    ("kAfterNewDocSignalResponderService", "works when a document is made"),
    ("kDuringOpenDocSignalResponderService", "works when a document opens"),
    ("kAfterOpenDocSignalResponderService", "works when a document opens"),
    ("kBeforeCloseDocSignalResponderService", "works when a document closes"),
    ("kStartupShutdownService", "works when InDesign starts and quits"),
    ("kAppLazyStartupShutdownService", "works when InDesign starts and quits"),
    ("kImportProviderService", "places or opens a file format"),
    ("kExportProviderService", "exports a file format"),
    ("kImageReadFormatService", "reads a picture format"),
    ("kDrawEventService", "draws on the layout"),
    ("kGlobalTextAdornmentService", "draws on text"),
    ("kControlStripRegisterService", "adds to the Control panel"),
    ("kContentIteratorRegisterService", "adds a kind of content"),
    ("kAfterImportSignalResponderService", "works after a file is placed"),
    ("kAfterUpdateLinkSignalResponderService", "works when a link is updated"),
    ("kLinkResourceService", "handles links of its own kind"),
    ("kBehaviorService", "adds button and form actions"),
    ("kPathStrokerService", "adds stroke types"),
];
