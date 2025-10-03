# Ponctuateur

Ponctuateur is a LibreOffice extension to provide a find-and-replace-style dialog to tidy up punctuation in a French Writer document. Notably the goal is to convert quotation marks to the « french » style and add non-breaking spaces before punctuation marks.

## Building

Make sure you have the LibreOffice SDK installed. On Fedora this is in the `libreoffice-sdk` package. If you’re building LibreOffice from source make sure you have the `--enable-odk` in your `autogen.input`.

There should be a script called `setsdkenv_unix`. On Fedora this is installed in `/usr/lib64/libreoffice/sdk`. If you haven’t already, run the script and answer all of the configuration questions. This will create another script in your home directory which should be something like `~/libreoffice26.2_sdk/yourhostname/setsdkenv_unix.sh`. Source the script into your current shell environment like this:

```bash
source "$HOME/$(cd ~ && ls -d libreoffice??.?_sdk -t | head -n 1)/$HOSTNAME/setsdkenv_unix.sh"
```

Now you should be able to build the extension by just running `make`. This should also magically install the extension onto your LibreOffice installation.

## Using

Once the extension is installed the Ponctuateur can be found found in the “Tools→AddOn” menu of any Writer document. It has buttons for searching the next and previous occurences of something that it thinks needs fixing as well as a _replace_ button like in the normal find/replace dialog. You can configure the search with the following tick boxes:

* Guillemets français

When this checkbox is selected the ponctuateur will try to replace quotation marks with the « french ones », including adding a non-breaking space.

* Espace insécable avant ponctuation

This will make the ponctuateur try to insert non-breaking spaces before the punctuation marks ?, !, : and ;.

* Deux niveaux de guillemets

If this is selected then the Ponctuateur will try to detect when a quote is embedded inside another quote. In that case it will use “english”-style quotation marks for the inner one, like this: « Je crois que Jean voulais dire “potato”, non ? ».

* Espaces fines

If you select this then the Ponctuateur will use U+202F NARROW NO-BREAK SPACE for most of the non-breaking spaces. This is slightly narrower than a regular space and it looks nicer. In either case the wider space is always used before “:” because that is the recommended style.

* Avancer automatiquement après replacement

If you want to carefully check the changes that the Ponctuateur is making then you can untick this checkbox. That way whenever a replacement is made the cursor stays on the text so you can see what it did.
