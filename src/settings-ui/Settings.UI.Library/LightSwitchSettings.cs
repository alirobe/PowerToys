// Copyright (c) Microsoft Corporation
// The Microsoft Corporation licenses this file to you under the MIT license.
// See the LICENSE file in the project root for more information.

using System;
using System.Collections.Generic;
using System.Reflection;
using System.Text.Json.Serialization;
using ManagedCommon;
using Microsoft.PowerToys.Settings.UI.Library;
using Microsoft.PowerToys.Settings.UI.Library.Helpers;
using Microsoft.PowerToys.Settings.UI.Library.Interfaces;

namespace Microsoft.PowerToys.Settings.UI.Library
{
    public class LightSwitchSettings : BasePTModuleSettings, ISettingsConfig, ICloneable, IHotkeyConfig
    {
        public const string ModuleName = "LightSwitch";

        public LightSwitchSettings()
        {
            Name = ModuleName;
            Version = Assembly.GetExecutingAssembly().GetName().Version.ToString();
            Properties = new LightSwitchProperties();
        }

        [JsonPropertyName("properties")]
        public LightSwitchProperties Properties { get; set; }

        public HotkeyAccessor[] GetAllHotkeyAccessors()
        {
            var hotkeyAccessors = new List<HotkeyAccessor>
            {
                new HotkeyAccessor(
                    () => Properties.ToggleThemeHotkey.Value,
                    value => Properties.ToggleThemeHotkey.Value = value ?? LightSwitchProperties.DefaultToggleThemeHotkey,
                    "LightSwitch_ThemeToggle_Shortcut"),
            };

            return hotkeyAccessors.ToArray();
        }

        public ModuleType GetModuleType() => ModuleType.LightSwitch;

        public object Clone()
        {
            return new LightSwitchSettings()
            {
                Name = Name,
                Version = Version,
                Properties = new LightSwitchProperties()
                {
                    ChangeSystem = new BoolProperty(Properties.ChangeSystem.Value),
                    ChangeApps = new BoolProperty(Properties.ChangeApps.Value),
                    ScheduleMode = new StringProperty(Properties.ScheduleMode.Value),
                    LightTime = new IntProperty((int)Properties.LightTime.Value),
                    DarkTime = new IntProperty((int)Properties.DarkTime.Value),
                    SunriseOffset = new IntProperty((int)Properties.SunriseOffset.Value),
                    SunsetOffset = new IntProperty((int)Properties.SunsetOffset.Value),
                    Latitude = new StringProperty(Properties.Latitude.Value),
                    Longitude = new StringProperty(Properties.Longitude.Value),
                    ToggleThemeHotkey = new KeyboardKeysProperty(Properties.ToggleThemeHotkey.Value),
                    EnableDarkModeProfile = new BoolProperty(Properties.EnableDarkModeProfile.Value),
                    EnableLightModeProfile = new BoolProperty(Properties.EnableLightModeProfile.Value),
                    DarkModeProfile = new StringProperty(Properties.DarkModeProfile.Value),
                    LightModeProfile = new StringProperty(Properties.LightModeProfile.Value),
                    WebcamAmbientLightThreshold = new IntProperty((int)Properties.WebcamAmbientLightThreshold.Value),
                    WebcamCheckIntervalMinutes = new IntProperty((int)Properties.WebcamCheckIntervalMinutes.Value),
                    WebcamMaxSwitchesPerHour = new IntProperty((int)Properties.WebcamMaxSwitchesPerHour.Value),
                    UseWebcamRefinement = new BoolProperty(Properties.UseWebcamRefinement.Value),
                },
            };
        }

        public string GetModuleName()
        {
            return Name;
        }

        public bool UpgradeSettingsConfiguration()
        {
            bool settingsUpgraded = false;

            if (Properties.WebcamAmbientLightThreshold == null)
            {
                Properties.WebcamAmbientLightThreshold = new IntProperty(LightSwitchProperties.DefaultWebcamAmbientLightThreshold);
                settingsUpgraded = true;
            }

            if (Properties.WebcamCheckIntervalMinutes == null)
            {
                Properties.WebcamCheckIntervalMinutes = new IntProperty(LightSwitchProperties.DefaultWebcamCheckIntervalMinutes);
                settingsUpgraded = true;
            }

            if (Properties.WebcamMaxSwitchesPerHour == null)
            {
                Properties.WebcamMaxSwitchesPerHour = new IntProperty(LightSwitchProperties.DefaultWebcamMaxSwitchesPerHour);
                settingsUpgraded = true;
            }

            if (Properties.UseWebcamRefinement == null)
            {
                Properties.UseWebcamRefinement = new BoolProperty(LightSwitchProperties.DefaultUseWebcamRefinement);
                settingsUpgraded = true;
            }

            return settingsUpgraded;
        }
    }
}
