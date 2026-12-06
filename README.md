# Marshmallow Roaster
## Features
1. Archives your Marshmallow QA messages without requiring **ANY** credentials
2. Saves the message image `.png`s alongside a `.txt` copy of the message contents
3. Timestamps all images and messages based when they were received in local time

## Prerequisites
1. Your Marshmallow QA account has "Email notifications" turned on under "Notification settings" in "Settings"
2. The configured e-mail address is a Gmail address
3. You've not deleted any e-mails with the subject of "新しいマシュマロが飛んできました！" or "A new marshmallow has flown in!"

## Setup
1. Log into the e-mail address you configured for Marshmallow notifications at https://mail.google.com
2. Start a new search for "from:noreply@marshmallow-qa.com"
3. Click the checkbox on the upper left
4. Click "Select all conversations that match this search" from the line that appears below the checkbox
5. Click the "⋮" button to the right of the checkbox
6. Under "Label as" select "Create new"
7. Give this new label a unique name and click "Create"
8. Go to https://takeout.google.com/
9. Click "Deselect all" to the right of "Products"
10. Scroll down until you see "Mail"
11. Click the checkbox to the right of "Mail"
12. Click "All Mail data included"
13. Uncheck "Include all messages in Mail"
14. Uncheck every checked box below
15. Check the box to the left of the custom label you created in step #7
16. Click "OK"
17. Click "Next step" at the bottom of the page
18. "Transfer to" the destination of your choice
19. Keep "Frequency" at "Export Once", "File type:" at ".zip", and increase "File size" to 4GB (you likely won't actually need that much)
20. Once your Takeout request is complete, you'll have a .mbox file to use with MarshmallowRoaster

## Usage
1. `MarshmallowRoaster [.mbox file] [destination folder] [-v] (optional)`
2. Example: `MarshmallowRoaster "Z:/Marshmallow QA.mbox" "Z:/Maros"`
3. Example output:
<img width="1468" height="163" alt="image" src="https://github.com/user-attachments/assets/83013e51-d9bf-445a-8635-52ec335018d5" />

## Example Destination Folder Contents
<img width="217" height="437" alt="image" src="https://github.com/user-attachments/assets/700bb6f8-ec3b-4c69-a221-bc1f08af565e" />
