import json
from sklearn.model_selection import train_test_split
from sklearn.linear_model import LinearRegression

import numpy as np
import sys

class Record:
    def __init__(self,date,day_of_week,is_weekend,daily_limit_minutes,app_limits_minutes,usage_minutes,screen_time_total_minutes,night_usage_minutes):
        # x
        self.date = date
        self.day_of_week = day_of_week
        self.is_weekend = is_weekend
        self.daily_limit_minutes = daily_limit_minutes
        self.app_limits_minutes = app_limits_minutes

        # y
        self.usage_minutes = usage_minutes
        self.screen_time_total_minutes = screen_time_total_minutes
        self.night_usage_minutes = night_usage_minutes

childs: dict[str, list[Record]] = {}

def GetData(data):
    child_X = []
    child_Y = []

    child_records = data
    for i in range(1, len(child_records)):
        current_record = child_records[i]
        previous_record = child_records[i - 1]

        current_record["previous_day_screen_time"] = (previous_record["screen_time_total_minutes"])
        current_record["previous_day_night_usage"] = (previous_record["night_usage_minutes"])

        child_X.append([
            current_record["day_of_week"],
            current_record["is_weekend"],
            current_record["daily_limit_minutes"],
            current_record["previous_day_screen_time"],
            current_record["previous_day_night_usage"]
            #current_record.app_limits_minutes
        ])

        child_Y.append([
            #current_record.usage_minutes,
            current_record["screen_time_total_minutes"],
            current_record["night_usage_minutes"]
        ])

    new_X = [
        new["day_of_week"],
        new["is_weekend"],
        new["daily_limit_minutes"],
        new["previous_day_screen_time"],
        new["previous_day_night_usage"]
    ]

    return child_X,child_Y,new_X

def predictLinear(data,new):
    train_x, test_x ,train_y = GetData(data,new)
    print("======== Linear  ========")

    model = LinearRegression()
    model.fit(train_x, train_y)
    predictions = model.predict(test_x)

    return predictions




for line in sys.stdin:
    try:
        data = json.loads(line)

        child_id = data["child_id"]
        records = data["records"]
        new = data["new"]
        result = predictLinear(records,new)
        print(json.dumps({"child_id": child_id,"result": result}), flush=True)
    except Exception as e:
        print(json.dumps({"error": str(e)}), flush=True)