# Responsibilities and integration boundaries

[中文](Project-Boundaries.md) | **English**

MeldraUI provides components, themes, pure layout, UI Runtime, input/resource abstractions and neutral RenderFrame data. Optional platform and graphics integrations use environments supplied through host interfaces.

## Ownership

| Library | Consumer |
|---|---|
| Control interaction, product visuals, layout and frame data | Business state, commands and page composition |
| Runtime resources, input and UI lifecycle contracts | Windows, devices, frame loop and Present |
| Executor interface and optional serial-thread implementation | Driving injected queues, thread admission and shutdown order |
| Optional submitters and platform bindings | GPU synchronization, device recovery and application acceptance |

Dependencies point from consumers to the library. Builds, tests and exports require no application project. Products remain independent. Shared mechanisms do not read product themes or business values; products do not depend on demo hosts.

## Extension and compatibility

Consumers can implement public execution, platform or rendering interfaces. Graphics submitters and UI engines are separate replacement boundaries. Backend support does not certify all devices/drivers. Use headers, libraries and guides from the same release commit; see [host migration](Host-Integration-Migration.en.md).

This repository maintains generic APIs, examples and tests. Consumers maintain application pages, mappings, deployment and combined acceptance. See [validation](Validation.en.md) and [publishing](Publishing.en.md). Project-owned code uses [MIT](../LICENSE); dependency licenses remain separate.
