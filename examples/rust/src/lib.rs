use levilamina::{integrations::bus, prelude::*};

#[derive(Default)]
struct Demo {
    echo: Option<service::Registration>,
    ready: Option<bus::Subscription>,
}

fn respond(name: &str) -> Result<()> {
    // A regular Pier service exposed by an LSE script.
    let greeting = service::call("demo.greet", name)?;
    // Existing ll.exports functions do not need to register a Pier service.
    let sum = service::call(
        "pier.lse.call",
        r#"{"namespace":"PierLseDemo","function":"add","args":[2,3]}"#,
    )?;
    bus::publish("demo.reply", &format!("{greeting}; 2 + 3 = {sum}"))?;
    Ok(())
}

impl LeviMod for Demo {
    fn on_load(_: &ModContext) -> Result<Self> {
        Ok(Self::default())
    }

    fn on_enable(&mut self, _: &ModContext) -> Result<()> {
        let echo = service::register("demo.echo", |_, raw| Ok(raw.to_owned()))?;
        let ready = bus::subscribe("demo.ready", |_, name| {
            // Bus callbacks run on the publisher's thread. Enter LSE on the
            // server thread after the original script invocation has returned.
            let name = name.to_owned();
            if let Err(e) = Host::get().schedule(move || {
                if let Err(e) = respond(&name) {
                    Logger::get().error(&e.to_string());
                }
            }) {
                Logger::get().error(&e.to_string());
            }
            false // Pier bus: no veto
        })?;
        self.echo = Some(echo);
        self.ready = Some(ready);
        Ok(())
    }

    fn on_disable(&mut self, _: &ModContext) -> Result<()> {
        self.ready = None;
        self.echo = None;
        Ok(())
    }
}

levilamina::register_mod!(Demo);
