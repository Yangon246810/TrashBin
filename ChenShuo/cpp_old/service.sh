sudo cp ./trashClassification.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable trashClassification.service
# reboot