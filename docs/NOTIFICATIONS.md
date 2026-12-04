# Notifications

## Foreground completion

The chat service must determine completion from the documented response completion/terminal event, not an inactivity timer or visual guess. Non-streaming responses complete only after a successful complete response has been parsed.

The initial implementation target is an in-app/native foreground notification. Sound is optional and must respect user preferences.

## Background limits

Do not claim that a taiHEN plugin keeps a suspended application alive or guarantees network processing. A separate plugin is deferred until testing demonstrates a concrete native notification capability that the application cannot provide.

If an optional component is eventually justified:
- never install it automatically;
- never edit ur0:tai/config.txt automatically;
- no prompt, response body or API token in event messages;
- document install, removal and safe defaults;
- do not make the main VPK depend on it.
